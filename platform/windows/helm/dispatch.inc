// SPDX-License-Identifier: MPL-2.0
  const bool wasSlow=ctl.course.slowed;
  auto b=(session->*decide)(idle,point,own,coast||defer||correction,serial,tick,retry);
  if(correction && b==helm::Button::none && own && !coast && !defer && !ctl.course.pending && !ctl.course.count && ctl.active()){
    b=ctl.course.issue(correction==helm::left?helm::Button::port:helm::Button::starboard,correction,serial,tick);
    guidance.corrected=true;
    Log("P10 assist %llu %d %u %u",now,tick,guidance.lane,correction);
  }
  if(b!=helm::Button::none){
   stamp=leg43::records;tail=false;
   Log("H43 intent %llu %d %d %u\n",now,tick,int(b),session->control.course.keys.down);
   if(b==helm::Button::launch||b==helm::Button::port||b==helm::Button::starboard){
    auto vessel=leg43::object(ops,0x335a1c8,bound.ship,24);
    long long vx{},vy{};
    int n=vessel&&get(vessel+0xad8,vx)&&get(vessel+0xae0,vy)?helm::sector(vx,vy):-1;
    if(n>=0){
     int turn=b==helm::Button::port?1:b==helm::Button::starboard?-1:0;
     const int sector=(n+turn+72)%72;
     const auto request=++heading::sequence;
     if(auto reason=heading::fly(sector,request,serial)){
      heading::pending={};
      heading::trace("route=native event=rejected id=%llu fleet=%u sector=%d reason=%s",request,bound.fleet,sector,reason);
      ctl.course.pending=false;
      ctl.course.clear_input();
      if(idle)ctl.course.launched=false;
      if(std::string_view(reason)=="invalid_command")
       status("rejected",L"航点未获准 | 可交还后右键返航",bound.ship);
     }else if(wasSlow && b==helm::Button::launch){
      speed(Action::resume);
     }
    }else ctl.course.pending=false;
   }else if(b==helm::Button::slow)speed(Action::slow);
  }
