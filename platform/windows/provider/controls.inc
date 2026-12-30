// SPDX-License-Identifier: MPL-2.0
#define PLAYLIST_EXPORT __declspec(dllexport)
#include "plugins/music/port.h"
#include <iag_native_runtime/windows_camera_live.h>
using State=playlist::State;
bool admitted(){
 return valid()&&mis::life::current()==generation&&!mis::life::retiring()&&!mis::services::closed();
}
extern "C" PLAYLIST_EXPORT bool playlist_local(mis_ref ticket) noexcept {
 using namespace iag::native_runtime::camera_462;
 uint32_t id{};
 if(!admitted()||!mis::planet_start::capture(ticket,id))return false;
 LiveCameraOps ops{*g_game};
 auto object=[&](int type,uint32_t ref){
  const auto& row=kSelectables[type];
  return ResolveDatabaseObject(ops.reader(),ops.module_base(),row.database_rva,row.null_rva,row.id_offset,ref);
 };
 uint32_t country=id;
 if(ticket.kind==2){
  auto planet=object(kSelectablePlanet,id);
  if(!planet||!ops.reader().Read(planet+0x540,country))return false;
 }else if(ticket.kind==64||ticket.kind==8){
  if(ticket.kind==8){
   auto ship=object(kSelectableShip,id);
   if(!ship||!ops.reader().Read(ship+kSelectables[kSelectableShip].selectable_offset+kShipSpatialFleetOffset,id))return false;
  }
  auto fleet=object(kSelectableFleet,id);
  if(!fleet||!ops.reader().Read(fleet+g_game->profile().navigation.windows_fleet_owner_ref_offset,country))return false;
 }else if(ticket.kind!=4)return false;
 auto audience=ResolveDatabaseObject(ops.reader(),ops.module_base(),0x335a1e8,0x3358118,
                                     g_game->profile().core.country_id_offset,country);
 return session::local_audience(reinterpret_cast<const void*>(audience));
}
State state(){
 if(!admitted())return State::unavailable;
 auto s=mem<int>(manager,176);
 return s>=0&&s<=2?State(s):State::unavailable;
}
bool command(){
 if(!admitted())return false;
 const auto level=mis::life::dispatch_depth();
 if(level<=1)return level==1;
 // Nested commands must belong to the current verified effect. Recheck the
 // live borrow and local audience here, without caching permission across calls.
 using namespace mis::planet_start;
 if(level!=depth||!ordinary||site_origin!=O::sync_effect||!node||!subject||
    !declared(publisher,word,site_origin,subject->kind))return false;
 // Country effects use an unborrowed id. Their outer word may own a planet ticket.
 const auto ticket=subject->kind==4 ? mis_ref{4,raw} : mis::refs::word_frame().subject;
 return playlist_local(ticket);
}
bool toggle(){
 return command()&&current()&&((bool(*)(U))(image+0x10328d0))(manager);
}
void end_instance(U p,float seconds){
 if(!p||mem<int>(p,20)!=4)return;
 float gain=mem<float>(p,64);
 if(seconds>0&&gain>0)mem<float>(p,76)=seconds/gain;
 else mem<int>(p,20)=0;
}
bool stop_native(){
 if(!command()||!current())return false;
 auto old=mem<unsigned>(manager,160);
 ((void(*)(U))(image+0x1032b00))(manager);
 end_instance(lookup(old),0);
 return !mem(manager,160);
}
bool advance(){
 if(!command()||!mem(manager,144))return false;
 ((void(*)(U))(image+0x1032c30))(manager);
 if(!mem(manager,160)&&mem(manager,152))((bool(*)(U))(image+0x1032630))(manager);
 return current()!=0;
}
// Renew a short native inter-song gap. If frames end, the delay expires.
void gap(bool hold){
 if(!admitted())return;
 auto& delay=mem<double>(manager,104);
 if(!hold){delay=-1.;return;}
 if(mem(manager,160))return;
 auto clock=mem(image,0x339af78);
 if(!clock)return;
 mem<double>(manager,112)=((double(*)(U))mem(mem(clock),40))(clock);
 delay=5.;
}
bool select_native(const char* key,float in,float out){
 if(!command()||!key||!*key)return false;
 auto n=mem<int>(manager,44);
 for(int i=0;i<n;i++){
  auto s=mem(mem(manager,32),i*8);
  if(!s||!mem(s,96)||strcmp(title(s),key))continue;
  auto old=mem<unsigned>(manager,160);
  if(!((bool(*)(U,U))(image+0x10326e0))(manager,s))return false;
  auto p=current();
  if(old!=mem<unsigned>(manager,160))end_instance(lookup(old),out);
  // Native selection can keep a different playlist entry for the same song.
  auto active=mem(manager,152),resource=mem(s,96);
  if(!p||!active||mem(active,96)!=resource||mem(p,8)!=resource||strcmp(title(active),key))return false;
  if(mem<unsigned>(manager,160)!=old&&in>0&&mem<float>(p,68)>0){
   ((void(*)(U,float))(image+0x1cc82e0))(p,0);
   mem<float>(p,76)=in/mem<float>(p,68);
   mem<int>(p,20)=3;
  }
  return true;
 }
 return false;
}
extern "C" PLAYLIST_EXPORT const playlist::Port* playlist_port(){
 static constexpr playlist::Port p{state,select_native,toggle,stop_native,advance,gap};
 return &p;
}
