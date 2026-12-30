// SPDX-License-Identifier: MPL-2.0
// Included inside leg43. A native point may have no scripted fleet action.
static bool matchOrder(heading::Ticket& t,bool first){
 if(!t.id||revision!=t.revision||!seat.same(t.seat)||!seat.same(resolve(seat.ship)))return false;
 LiveCameraOps ops{*g_game};
 auto& r=ops.reader();
 auto f=object(ops,0x3357ba0,seat.fleet,48);
 uintptr_t order{},vt{};
 unsigned waiting{},actions{},system{};
 unsigned short serial{},type{};
 long long x{},y{};
 auto& m=g_game->profile().move_fleet;
 if(!f||!r.Read(f+0x2e4,waiting)||waiting||!r.Read(f+0x1224,actions)||actions>1||
    !r.Read(f+m.fleet_executing_order_offset,order)||!order||
    !r.Read(order,vt)||vt!=g_game->Address(m.move_order_vtable)||
    !r.Read(order+m.order_type_offset,type)||type!=m.move_order_type||
    !r.Read(order+m.order_serial_offset,serial)||
    !r.Read(order+m.order_destination_system_offset,system)||system!=seat.system||
    !r.Read(order+56,x)||x!=t.x||!r.Read(order+64,y)||y!=t.y)return false;
 helm::Leg action{};
 if(actions){
  if(!shot(action,false))return false;
  // Retargeting can update the executing point while the original jump
  // action still refers to the star. The point above must match our ticket.
  if(action.x!=x||action.y!=y){
   const auto& tail=heading::arrival;
   if(serial!=tail.serial||receipt.action!=action.action||!tail.leg.matches(action))return false;
  }
 }
 // Native retargets can reuse both the order slot and serial zero.
 // An unchanged old point alone cannot acknowledge a new request.
 if(first&&serial==t.previous&&receipt.action&&x==receipt.x&&y==receipt.y)return false;
 if(!first)return order==t.order&&serial==t.serial&&(!actions||receipt.action==action.action);
 t.order=order;t.serial=serial;
 receipt={seat.world,actions?action.action:order,seat.fleet,seat.ship,seat.system,x,y};
 return true;
}
static void acceptNative(){
 auto& t=heading::pending;
 if(!matchOrder(t,true))return;
 heading::confirmed=t;
 session->control.course.pending=false;
 ++records;
 heading::trace("route=native event=order id=%llu fleet=%u serial=%u x=%lld y=%lld",t.id,seat.fleet,unsigned(t.serial),t.x,t.y);
 t={};
}
static bool nativeOwned(){return matchOrder(heading::confirmed,false);}
