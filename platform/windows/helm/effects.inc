// SPDX-License-Identifier: MPL-2.0
 switch(i){
 case helm::module::lane_begin:break;
 case helm::module::lane_cursor:
  if(!lane::committed&&lane::pending.seat.same(leg43::seat))lane::preview=lane::origin(s->object_id);
  break;
 case helm::module::slow_on:case helm::module::slow_off:
  if(session->control.driving()&&drive24::bound.same(leg43::seat)&&s->object_id==drive24::bound.fleet){
   session->control.course.speedReceipt(i==helm::module::slow_on);
   heading::trace("route=native event=speed fleet=%u slow=%d",s->object_id,int(session->control.course.slowed));
  }
  break;
 case helm::module::lane_open:case helm::module::lane_blocked:lane::observe(s->object_id,i==helm::module::lane_open);break;
 case helm::module::lane_sent:case helm::module::lane_done:lane::finish(s->object_id,i==helm::module::lane_sent);break;
 case helm::module::take:{auto before=leg43::revision;deckTake(s);if(before!=leg43::revision)lane::reset();break;}
 case helm::module::busy:drive24::reject(s,1);break;
 case helm::module::ineligible:drive24::reject(s,2);break;
 case helm::module::release:{
  auto before=leg43::revision;
  auto seat=leg43::seat;
  const bool cameraFailed=drive24::handoff.cameraFailed;
  leg43::release(s);
  if(drive24::handoff.confirm(seat,before,leg43::revision)){
   heading::trace("route=native event=released fleet=%u ship=%u",seat.fleet,seat.ship);
   if(!cameraFailed)drive24::status("returned",L"地图 | 已交还，选中舰队后可右键下令");
  }
  break;
 }
 }
}


