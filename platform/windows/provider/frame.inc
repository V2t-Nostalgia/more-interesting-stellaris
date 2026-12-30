// SPDX-License-Identifier: MPL-2.0
#include "services.h"

namespace {
using Idle=void(*)(void*,bool);
Idle orig;
using Activate=void(*)(void*);
Activate original_activate;
void* *activation_slot;
void on_activate(void* self){
 session::activate(self);
 original_activate(self);
 Log("session activation=%llu mp=%u",session::serial,unsigned(session::mode));
}
void** slot;
DWORD owner;
mis::life::Edge up,down;
mis::life::Frame update;
const void* world;
uint64_t generation,serial,epoch;
bool changing;
bool valid(){
 return GetCurrentThreadId()==owner&&world&&session::matches(epoch,world);
}

uint32_t service_country() noexcept {
 if(catalog::auxiliaries.empty())return UINT32_MAX;
 auto country=g_game->LocalObservedCountry();
 return session::local_audience(country)?g_game->CountryId(country):UINT32_MAX;
}
bool ensure_world() noexcept {
 if(GetCurrentThreadId()!=owner||!up||changing||mis::life::dispatch_depth()||mis::services::closed())return false;
 if(world&&valid()&&!mis::life::retiring()){
  catalog::refresh_services(service_country());
  return mis::life::current()==generation;
 }
 changing=true;
 struct Exit { ~Exit(){changing=false;} } exit;
 if(world){
  if(catalog::movie && !catalog::stop_movie(generation))Log("film cleanup pending gen=%llu",generation);
  if(down(generation)){catalog::leave_services();mis::language::close();world=nullptr;Log("world retired gen=%llu",generation);}
  if(world)return false;
 }
 const auto gs=g_game->CurrentGameState();
 const auto stamp=session::serial;

 if(stamp==epoch && !session::mode)return false;
 if(!gs||!session::active()||!g_game->LocalObservedCountry()||
    gs!=g_game->CurrentGameState()||stamp!=session::serial)return false;
 const auto previous=epoch;
 world=gs;epoch=stamp;
 ++generation;
 catalog::enter_services(service_country(),generation);
 if((catalog::movie && !catalog::start_movie(generation)) || !up(generation)){
  catalog::leave_services();world=nullptr;epoch=previous;return false;
 }
 mis::language::open();
 Log("world live gen=%llu activation=%llu mp=%u lobby=%d",generation,epoch,unsigned(session::mode),session::lobby);
 return valid() && mis::life::current()==generation && !mis::life::retiring();
}
void idle(void* self,bool run){
 orig(self,run);
 if(ensure_world()&&update)update(generation,++serial);
}
bool swap(void** slot,void* before,void* after){
 DWORD old,tmp;
 if(!VirtualProtect(slot,sizeof(void*),PAGE_READWRITE,&old))return false;
 auto p=InterlockedCompareExchangePointer(slot,after,before);
 VirtualProtect(slot,sizeof(void*),old,&tmp);return p==before;
}
bool install(mis::life::Edge a,mis::life::Edge b,mis::life::Frame f) noexcept try {
 if(!a||!b||!f||up||!g_game)return false;
 auto& p=g_game->profile();
 slot=reinterpret_cast<void**>(g_game->Address(p.producer_queries.in_game_idler_vtable))+11;
 orig=reinterpret_cast<Idle>(g_game->Address(p.core.game_idler_idle));
 activation_slot=slot+7;
 original_activate=reinterpret_cast<Activate>(g_game->Address(0xa40ec0));
 if(!swap(activation_slot,(void*)original_activate,(void*)on_activate))return false;
 if(!swap(slot,(void*)orig,(void*)idle)){
  swap(activation_slot,(void*)on_activate,(void*)original_activate);
  return false;
 }
 owner=GetCurrentThreadId();up=a;down=b;update=f;
 mis::diagnostic("owner frame source installed"); return true;
}catch(...){return false;}
void remove_source() noexcept{catalog::leave_services();if(catalog::movie)catalog::revoke_movie();up=nullptr;swap(slot,(void*)idle,(void*)orig);swap(activation_slot,(void*)on_activate,(void*)original_activate);}
}

uint32_t catalog::current_audience(uint64_t id) noexcept {
 if(!valid()||changing||mis::services::closed()||mis::life::retiring()||
    generation!=id||mis::life::current()!=id)return UINT32_MAX;
 return service_country();
}

namespace mis::planet_start {
refs::PlanetWords verified_words() noexcept;
Sources verified_sources() noexcept {
 if(!catalog::active)return {};
 return {verified_words(),install,remove_source,nullptr,{},catalog::scripts,true};
}
}
