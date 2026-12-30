// SPDX-License-Identifier: MPL-2.0
#include "catalog.h"
#include "planet_start.h"
#include "services.h"
#include "scope.h"
namespace mis::planet_start {
namespace {

using O=script::Origin;
struct Scope34 {void* v; uint64_t kind; uint32_t id;};
namespace pl=mis::effect_scope;
thread_local const Scope34* subject{};
thread_local unsigned depth{},raw{};
thread_local const void* node{};
thread_local life::Entry publisher{};
thread_local std::string_view word;
thread_local bool issued{};
thread_local O site_origin{};
thread_local bool ordinary{};
bool declared(life::Entry pub,std::string_view name,O o,uint64_t kind) noexcept {
 const bool local=o==O::presentation;
 if(!pub||!catalog::active||!(o==O::sync_effect||o==O::sync_trigger||(local&&kind==2)))return false;
 HMODULE module{};
 if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
    reinterpret_cast<LPCWSTR>(pub),&module))return false;
 for(auto& p:catalog::scripts)if(p.file && GetModuleHandleW(p.file)==module)
  for(auto& x:p.words)if(x.name&&name==x.name&&(kind&x.scopes)&&x.trigger==(o==O::sync_trigger)&&
      !x.text&&x.world_effect==local&&!x.page)return true;
 return false;
}
bool good(const Scope34* s){
 return s && (s->kind==2||s->kind==4||s->kind==64||s->kind==8) && s->id!=UINT32_MAX &&
  pl::detail::CallScopeIsValid(reinterpret_cast<const pl::CEventScope*>(s),pl::Build462Offsets().off_scope_vtable_is_valid);
}
uint32_t country_trigger_id(const void* scope) noexcept {

 auto object=pl::detail::ReadUnaligned<const void*>(scope,pl::Build462Offsets().off_scope_cached_ptr);
 if(!object)return static_cast<const Scope34*>(scope)->id;
 if(!g_game)return UINT32_MAX;
 return g_game->ReferenceForPdxObject(g_game->profile().diplomatic_action.countries,object).value_or(UINT32_MAX);
}
struct Site {
 const Scope34* scope; unsigned id; const void* object; life::Entry pub;
 std::string_view name; bool used; O origin; bool plain;
};
thread_local std::vector<Site> parents;
void enter(O o,const void* obj,const void* sc,life::Entry pub,std::string_view name) noexcept{
 if(depth++)parents.push_back({subject,raw,node,publisher,word,issued,site_origin,ordinary});
 subject=nullptr;node=nullptr;publisher=nullptr;word={};issued=ordinary=false;
 if(!obj||!pub||GetCurrentThreadId()!=owner||services::closed()||life::dispatch_depth()!=depth-1)return;
 auto s=static_cast<const Scope34*>(sc);
 if(!good(s))return;
 const bool block=o==O::sync_effect && language::registered(obj,pub,s->kind);
 if(!block&&!declared(pub,name,o,s->kind))return;
 if(o==O::sync_effect && depth==1){
  if(!ensure_world())return;
 }else if(!valid()||life::retiring()||life::current()!=generation)return;
 ordinary=!block;site_origin=o;
 Log("Site34 %llu %s kind=%u ok=%d",GetTickCount64(),name.data(),s?unsigned(s->kind):0,int(good(s)));
 if(!good(s))return;
 subject=s;node=obj;raw=s->id;word=name;publisher=pub;
}
void leave() noexcept{
 if(!--depth){node=nullptr;subject=nullptr;word={};ordinary=false;issued=false;publisher=nullptr;return;}
 auto p=parents.back();parents.pop_back();
 subject=p.scope;raw=p.id;node=p.object;publisher=p.pub;word=p.name;
 issued=p.used;site_origin=p.origin;ordinary=p.plain;
}
void destroyed(const void* n) noexcept{if(node==n)node=nullptr;for(auto& p:parents)if(p.object==n)p.object=nullptr;}
const void* authorize(life::Entry pub,std::string_view name,O o,std::span<const std::string_view>& keys) noexcept{
 keys={};
 if(!node||!depth||issued||publisher!=pub||name!=word||o!=site_origin||life::dispatch_depth()!=depth)return nullptr;
 issued=true;return node;
}
const void* resolve(const void* s,uint32_t id,uint64_t gen) noexcept{
 if(!node||!depth||!issued||life::dispatch_depth()!=depth||services::closed()||gen!=generation||life::current()!=gen||
    subject!=s||raw!=id||!good(subject)||subject->id!=id||!valid())return nullptr;
 return subject;
}
}
bool capture(mis_ref r,uint32_t& id) noexcept{

 if(site_origin==O::presentation||!node||!depth||!publisher||life::dispatch_depth()!=depth||services::closed()||life::retiring()||
    !valid()||life::current()!=generation||!good(subject)||subject->kind!=r.kind||subject->id!=raw)return false;

 if(r.kind==4){if(issued||r.id!=raw)return false;}
 else if(!issued||refs::word_frame().route!=node||!refs::script_alive(r,generation))return false;
 id=raw;
 Log("Scope34 %llu %s kind=%u ref=%u raw=%u world=%llu",GetTickCount64(),word.data(),r.kind,r.id,id,generation);
 return true;
}
refs::PlanetWords verified_words() noexcept {
 if(catalog::scripts.empty())return {};
 return {authorize,resolve,nullptr,{enter,leave,destroyed,country_trigger_id},64,true,true};
}
}
