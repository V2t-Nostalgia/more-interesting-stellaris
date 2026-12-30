// SPDX-License-Identifier: MPL-2.0
#include "provider.h"
#include <cstdio>
#include <atomic>
#include <cstring>
#include <string>
#include <map>
#include <vector>
#include <tuple>
#ifdef MIS_INSTALLED
#include "../life/bind.h"
#endif

namespace mis::script {
namespace {
// Opaque Windows handle values, compared only. Reset drops the binding, never
// the serial, so a stale handle cannot alias a later database on any thread.
std::atomic<uintptr_t> issued{};
const mis_script_handle* issue() noexcept {
    auto n=issued.load();
    do {
        if(n==UINTPTR_MAX)return nullptr;
    } while(!issued.compare_exchange_weak(n,n+1));
    return reinterpret_cast<const mis_script_handle*>(n+1);
}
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
    unsigned busy{};
    std::vector<Entry> entries;
    std::vector<Target> actions;
    std::map<std::tuple<uintptr_t,uint64_t,uint64_t>,const void*> scenes;
};
// Foreign threads have no provider or current database.
thread_local State s;
thread_local unsigned localDepth;
int deny(const char* why) noexcept {
    if(s.svc.reject)s.svc.reject(why);
    return 0;
}
int ticket_error(const mis_script_handle* h,const char* why) noexcept {
    char message[160];
    std::snprintf(message,sizeof message,"script ticket %llu: %s",
                  static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(h)),why);
    return deny(message);
}
struct Guard {
    Guard(){++s.busy;}
    ~Guard(){--s.busy;}
};
uint32_t kind(const char* p) noexcept {
    if(!p)return 0;
    if(!std::strcmp(p,"planet"))return 2;
    if(!std::strcmp(p,"country"))return 4;
    if(!std::strcmp(p,"fleet"))return 64;
    return 0;
}
// The game databases are unavailable at plugin admission. Copy the declaration
// now and resolve its ticket on each database build, after admission commits.
thread_local std::vector<Entry> declarations;
#ifdef MIS_INSTALLED
const mis_script_handle* declare(const mis_script* v) noexcept try {
    auto owner=life::staged_entry();
    if(!owner || s.busy || localDepth || s.phase!=Phase::empty || !v ||
       !v->text || !*v->text || !kind(v->scope) ||
       (v->kind!=MIS_TRIGGER && v->kind!=MIS_EFFECT))return nullptr;
    auto route=reinterpret_cast<const void*>(owner);
    for(auto& e:declarations)
        if(e.route==route && e.kind==kind(v->scope) && e.type==v->kind && e.source==v->text)return e.handle;
    auto h=issue();
    if(h)declarations.push_back({route,kind(v->scope),v->kind,v->text,h,nullptr});
    return h;
}catch(...){return nullptr;}
#endif
void clear() noexcept {
    s.scenes.clear();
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
    if(s.phase!=Phase::world)return 0;
    Guard lock;
    auto f=s.svc.current();
    if(localDepth || !h || !allowed(f,ref,type==MIS_EFFECT))return ticket_error(h,"dispatch refused in this frame or world");
    for(auto& e:s.entries){
        if(e.handle!=h)continue; // Never dereference caller-provided handles.
        if(!e.code || e.type!=type || e.kind!=ref.kind || e.route!=f.route ||
           !s.svc.alive(ref,s.last))return ticket_error(h,"dispatch refused for this route, type or subject");
        if(type==MIS_TRIGGER)return s.svc.test(ref,e.code)?1:0;
        s.svc.run(ref,e.code);
        return 0;
    }
    return ticket_error(h,"dispatch refused, unknown or expired ticket");
}
int test(mis_ref r,const mis_script_handle* h) noexcept {return dispatch(r,h,MIS_TRIGGER);}
void run(mis_ref r,const mis_script_handle* h) noexcept {dispatch(r,h,MIS_EFFECT);}
void fire(const char* key,mis_ref r) noexcept {
    if(s.phase!=Phase::world || !key)return;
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
    // A sync effect without a plan still needs a sealed world for its callback.
    if(s.busy || localDepth || s.phase!=Phase::empty || !svc.current || !svc.alive ||
       ((!scripts.empty() || !declarations.empty()) && (!svc.compile || !svc.drop)) ||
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
        auto append=[&](const Declaration& d){
            const auto& v=d.script;
            const auto k=kind(v.scope);
            if(!d.route || !k || !v.text || !*v.text ||
               !((v.kind==MIS_EFFECT && svc.run) || (v.kind==MIS_TRIGGER && svc.test)))return false;
            // No runtime choice between different effects for a single route.
            for(auto& e:s.entries)if(e.route==d.route && e.type==v.kind)return false;
            s.entries.push_back({d.route,k,v.kind,v.text,nullptr,nullptr});
            return true;
        };
        for(const auto& d:scripts)if(!append(d))return reject();
        for(auto& e:declarations){
            if(e.type==MIS_TRIGGER ? !svc.test : !svc.run)return reject();
            s.entries.push_back(e);
        }
        // Compile exclusively from the trusted snapshot. No plugin-supplied buffer reaches the compiler.
        for(size_t index=0;index<s.entries.size();++index){
            auto& e=s.entries[index];
            const mis_script v{e.kind==2?"planet":e.kind==64?"fleet":"country",e.type,e.source.c_str()};
            auto* nested=svc.expansion;
            if(nested)nested->parent=e.route;
            e.code=svc.compile(v);
            if(nested)nested->parent=nullptr;
            // A failed declaration claims a null ticket. The owner reports its call site.
            if(!e.code){
                if(e.handle)ticket_error(e.handle,"failed to compile plugin declaration");
                e.handle=nullptr;
                if(nested)nested->children.clear();
                continue;
            }
            if(!e.handle)e.handle=issue();
            if(!e.handle){
                deny("script ticket issue failed: no unused native handle values remain");
                return reject();
            }
            if(nested){
                for(auto& child:nested->children)if(!append(child))return reject();
                nested->children.clear();
            }
        }
    } catch(...){return reject();}
    s.phase=Phase::loading;
    return true;
}
#ifdef MIS_INSTALLED
void discard(const void* owner) noexcept {
    std::erase_if(declarations,[&](const Entry& e){return e.route==owner;});
}
#endif
void bind(mis_host& h){
#ifdef MIS_INSTALLED
    if(h.abi==MIS_ABI && h.alive && s.phase==Phase::empty && !h.compile && !h.test && !h.run){
        h.compile=declare;h.test=test;h.run=run;
        return;
    }
#endif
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
namespace {
const void* scene(bool arm) noexcept {
    if(localDepth || s.phase!=Phase::world || !s.svc.identity)return nullptr;
    Guard guard;
    const auto f=s.svc.current();
    if(!allowed(f,f.subject,true) || !s.svc.alive(f.subject,s.last))return nullptr;
    const auto raw=s.svc.identity(f.subject);
    if(raw==UINT32_MAX)return nullptr;
    const auto key=std::tuple{f.publisher,(uint64_t(f.subject.kind)<<32)|raw,f.instance};
    if(arm){
        for(const auto& e:s.entries)
            if(e.handle && e.route==f.route && e.type==MIS_EFFECT && e.kind==f.subject.kind){
                try{return s.scenes.emplace(key,f.route).second?f.route:nullptr;}
                catch(...){return nullptr;}
            }
        return nullptr;
    }
    // A trusted synchronized completion or cancellation consumes once.
    auto it=s.scenes.find(key);
    if(it==s.scenes.end())return nullptr;
    auto route=it->second;
    s.scenes.erase(it);
    return route;
}
}
bool arm_scene() noexcept {return scene(true)!=nullptr;}
const void* take_scene() noexcept {return scene(false);}
void forget_scene(const void* route) noexcept {
    for(auto i=s.scenes.begin();i!=s.scenes.end();)
        if(i->second==route)i=s.scenes.erase(i);
        else ++i;
}
bool end_world() noexcept {
    if(s.busy || localDepth || s.phase!=Phase::world)return false;
    s.scenes.clear();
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
