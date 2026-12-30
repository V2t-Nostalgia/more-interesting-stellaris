// SPDX-License-Identifier: MPL-2.0
#include "compiler.h"
#include "script/domains.h"
#include "script/blocks.h"
namespace mis::language {
namespace {
using namespace script;
using namespace kit_script;
using Scope=planet_start::Scope34;
struct Route {
 std::unique_ptr<Callback> callback;
 RegisteredWord word;
 std::string location;
 bool ready{};
 const Route* parent{};
};
std::map<const void*,Route> routes;
Expansion expansion;
Frame current{};
mis_host table{};
bool active{},sealed{};
const Scope* here{};
uint32_t native_id{};
Frame frame() noexcept {
 if(current.origin==Origin::loading || !planet_start::ordinary)return current;
 auto f=refs::word_frame();
 f.route=reinterpret_cast<const void*>(f.publisher);
 return f;
}
const Scope* target() noexcept {return planet_start::ordinary?planet_start::subject:here;}
bool usable() noexcept {
 return active && valid() && life::current()==generation && !life::retiring() &&
   !services::closed() && here && domain(here->kind) && here->kind==current.subject.kind &&
   here->id==native_id && planet_start::good(here) &&
   (here->kind!=4 ? refs::script_alive(current.subject,generation) : native_id==current.subject.id);
}
bool alive(mis_ref r,uint64_t g) noexcept {
 if(planet_start::ordinary){
    uint32_t id{};
    return active && generation==g && planet_start::capture(r,id);
 }
 return usable() && generation==g && r.kind==current.subject.kind && r.id==current.subject.id;
}
void* build(const mis_script& s) noexcept {
 const auto mask=domain_id(s.scope);
 if(!mask)return nullptr;
 Log("R64 compile %s %s",s.scope,s.text);
 auto p=new(std::nothrow) Compiled{};
 if(!p)return nullptr;
 if(CompileScript(s,mask,p)&&p->children)return p;
 Release(p);delete p;return nullptr;
}
Services svc{
 []() noexcept{return frame();},alive,build,
 [](void* v) noexcept{auto p=static_cast<Compiled*>(v);Release(p);delete p;},
 [](mis_ref r,void* v) noexcept{
    if(!alive(r,generation))return false;
    return Test(*static_cast<Compiled*>(v),reinterpret_cast<const EventScopeHeader*>(target()));
 },[](mis_ref r,void* v) noexcept{
    if(alive(r,generation)){
        Log("R64 execute %s raw=%u ref=%u",domain(r.kind),target()->id,r.id);
        Execute(*static_cast<Compiled*>(v),reinterpret_cast<const EventScopeHeader*>(target()));
    }
 },nullptr,nullptr,[](const char* s) noexcept{Log("R64 rejected %s",s);},
 [](mis_ref r) noexcept{return alive(r,generation)?here->id:UINT32_MAX;},&expansion
};
thread_local mis_call *loading{},*running{};
thread_local std::string scratch,body;
thread_local bool submitted{},invalid{};
const char* block(mis_call* c,const void* node){
 if(!c || c!=loading)return nullptr;
 for(auto& p:c->args.items)if(&p==node && p.block){
    scratch.clear();
    if(append_block(p.children,scratch))return scratch.c_str();
 }
 return nullptr;
}
int submit(mis_call* c,const char* text){
 if(!c || c!=loading)return 0;
 if(submitted || !text || !*text){invalid=true;return 0;}
 body=text;submitted=true;return 1;
}
thread_local Callback* selected{};
bool permitted(mis_call* c){
 return c && c==running && !planet_start::ordinary && planet_start::depth==life::dispatch_depth() && usable();
}
int play(mis_call* c){
 if(!permitted(c)||!selected)return 0;
 auto cb=selected;selected=nullptr;
 return cb->invoke(table,current.subject);
}
int arm_instance(mis_call* c,uint64_t id){
 if(!permitted(c))return 0;
 current.instance=id;
 if(!selected || !arm_scene())return 0;
 selected=nullptr;return 1;
}
int take_instance(mis_call* c,uint64_t id){
 if(!permitted(c)||selected)return 0;
 current.instance=id;
 auto route=take_scene();
 if(!route)return 0;
 for(auto& [key,r]:routes)if(r.ready && r.callback.get()==route){
    selected=r.callback.get();current.route=route;return 1;
 }
 return 0;
}
}
mis_sync_v1_api api(mis_item_at_fn at,decltype(mis_sync_v1_api::effect) effect){
 return {sizeof(mis_sync_v1_api),at,effect,block,submit,play,
    [](mis_call* c){return arm_instance(c,0);},[](mis_call* c){return take_instance(c,0);},
    arm_instance,take_instance};
}
bool record(const void* obj,RegisteredWord word,mis_call* c,mis_plan_fn plan,uint64_t declared,uint64_t native) try {
 const auto name=domain(declared & native);
 Log("R64 read declared=%llu native=%llu bound=%s",declared,native,name?name:"reject");
 if(!name)return false;
 if(sealed||(current.route&&!expansion.parent)||loading||running)return false;
 struct End {~End(){loading=nullptr;body.clear();scratch.clear();}} end;
 loading=c;submitted=invalid=false;
 if(!plan(c)||!submitted||invalid)return false;
 Route item{std::make_unique<Callback>(name,"",std::move(body)),word,c->args.location};
 if(expansion.parent){
    for(auto& [key,r]:routes)if(r.callback.get()==expansion.parent){item.parent=&r;break;}
    for(auto p=item.parent;p;p=p->parent)if(p->word.identity==word.identity){
        std::string chain=word.label();
        for(auto q=item.parent;q;q=q->parent)chain=q->word.label()+" -> "+chain;
        Log("Recursive word rejected: %s",chain.c_str());
        return false;
    }
    std::vector<Action> actions;
    if(!item.callback->declare(expansion.children,actions))return false;
 }
 routes[obj]=std::move(item);
 return true;
}catch(...){return false;}
void forget(const void* obj){
 auto i=routes.find(obj);
 if(i!=routes.end()){forget_scene(i->second.callback.get());routes.erase(i);}
}
void open() noexcept try {
 if(!valid())return;
 if(!sealed){
    g_image=uintptr_t(GetModuleHandleW(nullptr));g_log=Log;
    std::vector<Declaration> ds;std::vector<Action> actions;
    for(auto& [key,r]:routes)if(!r.callback->declare(ds,actions))return;
    expansion={};
    current={Origin::loading,&routes};
    if(!prepare(svc,ds,actions)){current={};return;}
    table={};table.abi=MIS_ABI;script::bind(table);
    size_t index=0;
    for(auto& [key,r]:routes){
        r.parent=nullptr;
        ++index;
        current.route=r.callback.get();
        r.ready=r.callback->claim(table);
        if(!r.ready)Log("Sync script %zu failed to compile for %s",index,r.location.c_str());
    }
    current={};sealed=seal();
 }
 active=sealed && begin_world(generation);
 Log("R64 routes %zu active %d",routes.size(),int(active));
}catch(...){current={};Log("R64 setup failed");}
void close() noexcept {
 if(active && !end_world())return;
 active=false;here=nullptr;current={};
 if(reset()){table={};sealed=false;}
}
void invoke(const void* obj,const void* scope,life::Entry pub,mis_call* c,mis_run_fn run){
 if(!pub||!active||planet_start::ordinary||!planet_start::depth||
    life::dispatch_depth()!=planet_start::depth||!valid())return;
 struct Restore {
    Frame outer=current;
    const Scope* scope=here;
    uint32_t raw=native_id;
    Callback* callback=selected;
    mis_call* call=running;
    ~Restore(){current=outer;here=scope;native_id=raw;selected=callback;running=call;}
 } restore;
 auto it=routes.find(obj);
 if(it!=routes.end() && !it->second.ready)return;
 here=static_cast<const Scope*>(scope);
 if(!here || !registered(obj,pub,here->kind)){here=nullptr;return;}
 native_id=here->id;
 current={Origin::sync_effect,obj,generation,c->ref,reinterpret_cast<uintptr_t>(pub)};
 if(usable()){
    selected=it==routes.end()?nullptr:it->second.callback.get();
    if(selected)current.route=selected;
    running=c;
    try{run(c);}catch(...){Log("R64 sync callback failed");}
 }
}
}
