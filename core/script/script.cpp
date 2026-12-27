// SPDX-License-Identifier: MPL-2.0
#include "provider.h"
#include <array>
#include <atomic>
#include <cstring>
#include <string>
#include <vector>

struct mis_script_handle { unsigned char reserved; };

namespace mis::script {
namespace {
// Never recycle an address, even after a rejected load or database change.
std::array<mis_script_handle,4096> tokens{};
std::atomic_size_t issued{};
enum class Phase { empty, loading, sealed, world };
struct Entry {
    const void* route;
    uint32_t kind;
    mis_script_kind type;
    std::string source;
    const mis_script_handle* handle;
    void* code;
};
struct Target { Action action; const void* token; };
struct State {
    Phase phase{};
    Services svc{};
    uint64_t last{};
    bool busy{};
    std::vector<Entry> entries;
    std::vector<Target> actions;
};
// Foreign threads have no provider or current database.
thread_local State s;
thread_local unsigned localDepth;
int deny(const char* why) noexcept {
    if(s.svc.reject)s.svc.reject(why);
    return 0;
}
struct Guard {
    Guard(){s.busy=true;}
    ~Guard(){s.busy=false;}
};
uint32_t kind(const char* p) noexcept {
    if(!p)return 0;
    if(!std::strcmp(p,"planet"))return 2;
    if(!std::strcmp(p,"country"))return 4;
    if(!std::strcmp(p,"fleet"))return 64;
    return 0;
}
void clear() noexcept {
    s.phase=Phase::empty;
    for(auto& e:s.entries)if(e.code)s.svc.drop(e.code);
    s.entries.clear();
    s.actions.clear();
    s.svc={};
}
const mis_script_handle* claim(const mis_script* input) noexcept {
    if(s.busy || localDepth || s.phase!=Phase::loading || !input)return nullptr;
    Guard lock;
    auto ctx=s.svc.current();
    if(ctx.origin!=Origin::loading || !ctx.route || !input->text)return nullptr;
    for(const auto& e:s.entries)
        if(e.route==ctx.route && e.type==input->kind && e.kind==kind(input->scope)
           && e.source==input->text)return e.handle;
    deny("script not declared");
    return nullptr;
}
bool allowed(Frame f,mis_ref ref,bool write) noexcept {
    if(f.origin!=Origin::sync_effect && (write || f.origin!=Origin::sync_trigger))return false;
    return f.route && f.world==s.last && f.subject.kind==ref.kind && f.subject.id==ref.id;
}
int dispatch(mis_ref ref,const mis_script_handle* h,mis_script_kind type) noexcept {
    if(s.busy || s.phase!=Phase::world)return 0;
    Guard lock;
    auto f=s.svc.current();
    if(localDepth || !h || !allowed(f,ref,type==MIS_EFFECT))return deny("invalid script context");
    for(auto& e:s.entries){
        if(e.handle!=h)continue; // Never dereference caller-provided handles.
        if(e.type!=type || e.kind!=ref.kind || e.route!=f.route ||
           !s.svc.alive(ref,s.last))return deny("invalid script binding or subject");
        if(type==MIS_TRIGGER)return s.svc.test(ref,e.code)?1:0;
        s.svc.run(ref,e.code);
        return 0;
    }
    return deny("unknown script handle");
}
int test(mis_ref r,const mis_script_handle* h) noexcept {return dispatch(r,h,MIS_TRIGGER);}
void run(mis_ref r,const mis_script_handle* h) noexcept {dispatch(r,h,MIS_EFFECT);}
void fire(const char* key,mis_ref r) noexcept {
    if(s.busy || s.phase!=Phase::world || !key)return;
    Guard lock;
    auto f=s.svc.current();
    if(localDepth || !allowed(f,r,true)){deny("invalid action context");return;}
    for(const auto& t:s.actions){
        if(t.action.route==f.route && t.action.kind==r.kind && t.action.symbol==key){
            if(s.svc.alive(r,s.last))s.svc.fire(t.token,r); else deny("dead action subject");
            return;
        }
    }
    deny("undeclared action");
}
}
LocalOnly::LocalOnly() noexcept {++localDepth;}
LocalOnly::~LocalOnly(){--localDepth;}
bool prepare(Services svc,std::span<const Declaration> scripts,std::span<const Action> actions) noexcept {
    if(s.busy || localDepth || s.phase!=Phase::empty || !svc.current || !svc.alive ||
       (scripts.empty() && actions.empty()) ||
       (!scripts.empty() && (!svc.compile || !svc.drop)) ||
       (!actions.empty() && (!svc.resolve || !svc.fire)))return false;
    Guard lock;
    if(svc.current().origin!=Origin::loading)return false;
    s.svc=svc;
    auto reject=[](){clear();return false;};
    try {
        for(const auto& a:actions){
            if(!a.route || !a.symbol || !*a.symbol || (a.kind!=2 && a.kind!=4))return reject();
            for(auto& t:s.actions)if(t.action.route==a.route)return reject();
            auto token=svc.resolve(a.symbol,a.kind);
            if(!token)return reject();
            s.actions.push_back({a,token});
        }
        for(const auto& d:scripts){
            const auto& v=d.script;
            const auto k=kind(v.scope);
            if(!d.route || !k || !v.text || !*v.text ||
               !((v.kind==MIS_EFFECT && svc.run) || (v.kind==MIS_TRIGGER && svc.test)))return reject();
            // No runtime choice between different effects for a single route.
            for(auto& e:s.entries)if(e.route==d.route && e.type==v.kind)return reject();
            size_t i=issued.load();
            do { if(i>=tokens.size())return reject(); }
            while(!issued.compare_exchange_weak(i,i+1));
            s.entries.push_back({d.route,k,v.kind,v.text,&tokens[i],nullptr});
        }
        // Compile exclusively from the trusted snapshot. No plugin-supplied buffer reaches the compiler.
        for(auto& e:s.entries){
            const mis_script v{e.kind==2?"planet":e.kind==64?"fleet":"country",e.type,e.source.c_str()};
            e.code=svc.compile(v);
            if(!e.code)return reject();
        }
    } catch(...){return reject();}
    s.phase=Phase::loading;
    return true;
}
void bind(mis_host& h){
    if(h.abi!=MIS_ABI || localDepth || s.busy || s.phase!=Phase::loading ||
       h.compile || h.run || h.test || h.fire)return;
    if(!s.entries.empty())h.compile=claim;
    for(const auto& e:s.entries){
        if(e.type==MIS_EFFECT)h.run=run;
        else h.test=test;
    }
    if(!s.actions.empty())h.fire=fire;
}
bool seal() noexcept {
    if(s.busy || localDepth || s.phase!=Phase::loading)return false;
    s.phase=Phase::sealed;
    return true;
}
bool begin_world(uint64_t id) noexcept {
    if(s.busy || localDepth || s.phase!=Phase::sealed || id<=s.last)return false;
    s.last=id;
    s.phase=Phase::world;
    return true;
}
bool end_world() noexcept {
    if(s.busy || localDepth || s.phase!=Phase::world)return false;
    s.phase=Phase::sealed;
    return true;
}
bool reset() noexcept {
    if(s.busy || localDepth || s.phase==Phase::world)return false;
    Guard lock;
    clear();
    return true;
}
}


