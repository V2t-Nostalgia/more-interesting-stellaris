// SPDX-License-Identifier: MPL-2.0
namespace heading {

static const char* fly(int sector,uint64_t id,unsigned previous){
 if(!valid())return "game_thread_or_world";
 auto& game=*g_game;
 auto seat=leg43::seat;
 if(!session->control.active()||!lane::freeOrOwn(seat))return "seat_or_order_changed";
 auto& m=game.profile().move_fleet;
 auto fleet=game.ResolvePdxObject(m.fleets,seat.fleet);
 auto local=game.LocalObservedCountry();
 if(!fleet||!local||game.FleetControllerRef(fleet)!=game.CountryId(local))return "controller_changed";
 auto provider=static_cast<const std::byte*>(fleet)+m.fleet_coordinate_provider_offset;
 auto vt=*reinterpret_cast<void* const* const*>(provider);
 if(!game.IsModulePointer(vt)||!game.IsTextPointer(vt[1]))return "coordinate_provider";
 auto point=reinterpret_cast<const void*(*)(const void*)>(vt[1])(provider);
 struct Coordinate {uintptr_t vptr;long long x,y,height;unsigned origin;unsigned char flags,randomized,pad[2];};
 static_assert(sizeof(Coordinate)==40 && offsetof(Coordinate,randomized)==37);
 Coordinate target{};
 MemoryReader reader;
 if(!point||!reader.Read(point,0,target)||target.vptr!=game.Address(m.celestial_coordinate_vtable)||
    target.origin!=seat.system||!game.ResolvePdxObject(m.galactic_objects,target.origin))return "current_system";
 auto delta=helm::offset36(sector);
 const auto fits=[](long long p,long long d){return d>0?p<=LLONG_MAX-d:p>=LLONG_MIN-d;};
 if(!fits(target.x,delta.x)||!fits(target.y,delta.y))return "coordinate_overflow";
 const auto origin=target;
 target.randomized=0;

 using namespace windows_layouts;
 static_assert(kMove.size==0x58);
 auto layout=MoveFor(game.profile().build_id);
 if(!layout||m.command_size!=layout->size||m.celestial_coordinate_size!=sizeof target||
    m.command_vtable!=layout->vtable_rva)return "move_layout";
 if(!game.VerifyMoveCommand())return "move_entry";
 auto entry=reinterpret_cast<const unsigned char*>(game.Address(layout->factory_rva));
 if(!game.IsTextPointer(entry)||!game.IsTextPointer(entry+kMoveFactoryPrefix.size()-1)||
    memcmp(entry,kMoveFactoryPrefix.data(),kMoveFactoryPrefix.size()))return "factory_entry";
 auto cmd=game.FunctionAt<void*(*)()>(layout->factory_rva)();
 if(!cmd)return "factory_null";
 if(*static_cast<uintptr_t*>(cmd)!=game.Address(layout->vtable_rva))return "factory_type";
 auto destroy=[&](void* p){game.DestroyCommand(p);};
 std::unique_ptr<void,decltype(destroy)> owned(cmd,destroy);

 for(;;){
  target.x=origin.x+delta.x;target.y=origin.y+delta.y;
  if(!PopulateMovePayload(game.profile().build_id,m.command_size,sizeof target,game.Address(0),
       game.Address(layout->vtable_rva),{static_cast<std::byte*>(cmd),layout->size},
       std::as_bytes(std::span{&target,1}),seat.fleet))return "move_payload";
  if(game.IsCommandValid(cmd))break;
  if(double(origin.x)*delta.x+double(origin.y)*delta.y<=0)return "invalid_command";
  delta.x/=2;delta.y/=2;
  if(!delta.x&&!delta.y)return "invalid_command";
  if(confirmed.id&&previous==confirmed.serial&&origin.x+delta.x==confirmed.x&&origin.y+delta.y==confirmed.y)
   return "invalid_command";
 }
 if(!lane::freeOrOwn(seat))return "seat_changed";
 auto post=game.FunctionAt<void(*)(void*,bool)>(game.profile().session.post_command.offset);
 if(!game.IsTextPointer(reinterpret_cast<const void*>(post)))return "session_entry";
 post(cmd,false);
 owned.release();
 pending={seat,leg43::revision,id,target.x,target.y,previous};
 trace("route=native event=posted id=%llu fleet=%u system=%u sector=%d x=%lld y=%lld",id,seat.fleet,target.origin,sector,target.x,target.y);
 return nullptr;
}
}
