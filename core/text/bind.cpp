// SPDX-License-Identifier: MPL-2.0
#include "bind.h"
#include "../services.h"
#include "../life/bind.h"
#include <windows.h>
#include <atomic>
#include <map>
#include <utility>

namespace mis::text {
namespace {
enum class State { cold, starting, ready, publishing, stopped };
std::atomic<State> state{State::cold};
DWORD owner{};
Direct service;
Keys keys;
Lookup lookup{};
decltype(mis_host::text) add{};
struct Entry {std::string base,current;};
std::map<std::string,Entry,std::less<>> entries;
bool attached{},busy{},restoring{},bound{};
uint64_t world{},last{};
bool here() noexcept {return owner && owner==GetCurrentThreadId();}
bool valid(std::string_view s) noexcept {
    return !s.empty() && s.size()<=INT_MAX && s.find('\0')==s.npos &&
        MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s.data(),int(s.size()),nullptr,0)>0;
}
struct Guard {
    Guard(){busy=true;}
    ~Guard(){busy=false;}
};
bool active() noexcept {
    return !life::fenced() && !services::closed() && state.load()==State::ready && here() && world && !busy;
}
template<class F> bool publish(F f) noexcept {
    auto expected=State::ready;
    if(life::fenced() || services::closed() || !world || !state.compare_exchange_strong(expected,State::publishing)) return false;
    const bool ok=f();
    expected=State::publishing;
    state.compare_exchange_strong(expected,State::ready);
    return ok;
}
void* select_once(void* out,const Name* name,void* scope,Flag* persistent,Flag* direct) noexcept {
    if(!active() || !lookup || !out || !scope || !name || !name->data || !name->length ||
       !persistent || !direct || persistent==direct)
        return service.original(out,name,scope,persistent,direct);
    Guard guard;
    mis_ref ref{};
    std::string key;
    text_source::PublicRoute approved{};
    bool candidate=false;
    try {
        key.assign(name->data,name->length);
        candidate=valid(key) && service.authorize(approved) && approved.function==key && service.snapshot(scope,world,ref) &&
                  (ref.kind==2 || ref.kind==4) && ref.id!=UINT32_MAX;
    } catch(...) {}
    // Original consumes name/scope and constructs the fallback exactly once.
    auto result=service.original(out,name,scope,persistent,direct);
    if(life::fenced() || services::closed() || !candidate || result!=out || *persistent || *direct || !world ||
       state.load()!=State::ready) return result;
    try {
        std::string_view selected;
        const void* effective=nullptr;
        if(!service.inspect(out,selected,effective) ||
           !text_source::permits(approved,key,selected,world,ref,effective,publisher(key,approved.registration)) ||
           life::fenced() || services::closed() || state.load()!=State::ready) return result;
        auto p=lookup(key,ref);
        if(!p) return result;
        std::string copy(p);
        if(valid(copy)) publish([&]() noexcept {
            if(!service.assign(out,copy.data(),copy.size())) return false;
            *direct=1;
            return true;
        });
    } catch(...) {}
    return result;
}
void write(const char* key,const char* value) noexcept {
    if(!active() || !key || !value) return;
    Guard guard;
    try {
        auto it=entries.find(key);
        if(it==entries.end()) return;
        auto& e=it->second;
        if(value==e.current || !valid(value)) return;
        std::string next(value);
        publish([&]() noexcept {
            if(!keys.replace(it->first,e.current,next)) return false;
            e.current.swap(next);
            return true;
        });
    } catch(...) {}
}
}
uint64_t approve(void* image,text_source::Publisher entry,std::string_view key,
                 uint64_t scopes,const char* (*getter)(mis_call*)) noexcept {
    if (!image || !entry || !getter || !here() || !bound || !attached || !service.accept ||
        state.load()!=State::ready || services::closed()) return 0;
    const auto module=static_cast<HMODULE>(image);
    auto owned=[module](auto fn) {
        HMODULE ownerImage{};
        return GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
            GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            reinterpret_cast<LPCWSTR>(fn),&ownerImage) && ownerImage==module;
    };
    if (!owned(entry) || !owned(getter) ||
        GetProcAddress(module,"mis_plugin")!=reinterpret_cast<FARPROC>(entry)) return 0;
    // Unique on this system until reboot. Never serialize or reuse a grant.
    LUID id{};
    if (!AllocateLocallyUniqueId(&id)) return 0;
    const auto receipt=(uint64_t(uint32_t(id.HighPart))<<32)|id.LowPart;
    if (!receipt || !service.accept(image,entry,key,scopes,receipt)) return 0;
    return !services::closed() && state.load()==State::ready ? receipt : 0;
}
void registry(decltype(mis_host::text) reg,Lookup fn) noexcept {
    if(!here() || bound || state.load()!=State::ready) return;
    add=reg;lookup=fn;
}
void bind(mis_host& h) {
    if(!here() || bound || state.load()!=State::ready) return;
    bound=true;
    if(attached && service.accept && add && lookup && !h.text) h.text=add;
    if(!entries.empty() && !h.write) h.write=write;
}
bool prepare(Direct d,Keys k,std::span<const std::string_view> names) noexcept {
    auto expected=State::cold;
    if(!state.compare_exchange_strong(expected,State::starting)) return false;
    owner=GetCurrentThreadId();
    service=d;keys=k;
    auto fail=[](){stop();finish();return false;};
    try {
        if(!names.empty() && (!k.declared || !k.replace)) return fail();
        for(auto name:names){
            std::string base;
            if(!valid(name) || !k.declared(name,base) || !valid(base) ||
               !entries.emplace(std::string(name),Entry{base,base}).second) return fail();
        }
    } catch(...) {return fail();}
    if(d.original || d.snapshot || d.assign || d.open || d.close || d.inspect || d.authorize){
        if(!d.original || !d.snapshot || !d.assign || !d.open || !d.close || !d.inspect || !d.authorize) return fail();
        attached=true;
        if(!d.open(select_once)) return fail();
    }
    expected=State::starting;
    if((!attached && entries.empty()) || !state.compare_exchange_strong(expected,State::ready))
        return fail();
    return true;
}
bool begin(uint64_t epoch) noexcept {
    if(!here() || !bound || state.load()!=State::ready || world || busy ||
       restoring || epoch<=last) return false;
    world=last=epoch;
    return true;
}
bool end() noexcept {
    if(!here()) return false;
    world=0;
    restoring=true;
    if(busy) return false;
    Guard guard;
    for(auto& [name,e]:entries){
        if(e.current==e.base) continue;
        // Allocate before touching engine storage. No throwing work after success.
        try {
            std::string restored=e.base;
            if(!keys.replace(name,e.current,e.base)) return false;
            e.current.swap(restored);
        } catch(...) {return false;}
    }
    restoring=false;
    return true;
}
void stop() noexcept {state.store(State::stopped);}
bool finish() noexcept {
    if(!here() || state.load()!=State::stopped || busy) return false;
    bool closed=true;
    if(attached){
        Guard guard;
        closed=service.close();
        if(closed) attached=false;
    }
    if(!end() || !closed) return false;
    entries.clear();
    return true;
}
bool stop_startup() noexcept {
    if (state.load()==State::cold) return true;
    if (!here() || state.load()==State::starting) return false;
    stop();
    return finish();
}
}
