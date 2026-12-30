// SPDX-License-Identifier: MPL-2.0
using namespace helm::passage;
 using State=lane::State;
 auto& passage=drive24::passage;
 auto& guidance=drive24::guidance;
 unsigned correction=0;
 caption11::Frame hudName{win};
 bool steering=breakTurn||bool(session->control.course.keys.down&(helm::left|helm::right));
 breakTurn=false;
 auto& flight=passage.flight;
 auto& trip=passage.trip;
 auto& requested=passage.requested;
 auto& returnFrom=passage.returnFrom;

 auto& ctl=session->control;
 if(heading::arrival.leg.action&&(!ok||!read32(f+0x1224)))heading::arrival={};
 bool journey=false,freeze=false;
 if(!safe||!ctl.driving()||ctl.quit||(selected!=~0u&&selected!=bound.fleet)){
  if(trip.seat.valid()){
   lane::reset();trip={};
   if(ctl.quit)drop("leave",L"地图 | 保留原版航行");
  }
  tracked=scanDue=false;passage={};guidance={};requested=returnFrom=shown=~0u;
 }else if(trip.seat.valid()){
  auto prior=trip.state;
  if(steering&&prior==State::pending){
   lane::cancel(trip);
   if(trip.state==State::rejected){
    guidance.abort(passage,trip.to);Log("P10 cancel pending %llu",now);
   }
  }
  if(trip.state==State::pending&&!lane::issued&&!lane::committed){
   if(!lane::freeOrOwn(bound)||take43::current()!=bound.fleet){
    lane::cancel(trip);
   }else if(ctl.active()&&!paused&&focus&&!typing&&!ime&&lane::preview!=~0u){

    const bool go=lane::preview==trip.to;
    if(!go||(idle&&!ctl.course.speedPending)){
     lane::preview=~0u;
     lane::committed=go;
     if(!lane::adjacent(ops,bound.system,trip.to)||!lane::adjacent(ops,trip.to,bound.system)||
        !take43::post(go?Action::go:Action::next,bound)){
      lane::committed=false;lane::cancel(trip);
     }
    }
   }
  }
  if(lane::committed&&!lane::issued&&!bound.same(actual))lane::reset();
  auto state=lane::poll(trip);
  if(prior!=state)Log("P10 state %llu %d tick=%d tail=%d",now,int(state),tick,int(trip.tail));
  journey=true;
  freeze=state==State::transit||!ok||actual.system!=bound.system;
  if(state==State::replaced){
    drop("replace",L"地图 | 任务变更，保留新订单");
    trip={};lane::reset();
  }else if(state==State::rejected){
    status("rejected",L"航道未获准 | 可继续驾驶",bound.ship);
    journey=freeze=false;trip={};
  }else if(state==State::arrived && !paused && focus && !ime && !typing){
    auto dst=trip.seat;dst.system=trip.to;
    if(bound.system!=dst.system){
     hull42::View view{ops,id,snap,true};
     if(!passage.arriving(actual)||!f||read32(f+0x2e4)!=0||!view.current(generation))return;
     auto old=leg43::seat;
     leg43::seat=dst;
     if(!view.owned_visible(dst.ship)){leg43::seat=old;return;}
     SavedPlayerCamera temporary{};
     CameraObserverRequest req{};req.scope="helm";req.kind=CameraTargetKind::kShip;
     req.target_id=dst.ship;req.focus_follow=false;
     auto change=ApplyObserverCamera(ops,temporary,req);
     if(!change.ok||!hull42::viewer->drive([&](auto&){hull42::saved.last=change.after;return true;})){
       drop("camera",L"抵达 | 镜头不可用");trip={};return;
     }
     guidance={};passage.attachedAtDestination();bound=dst;heading::reset();leg43::receipt={};tracked=false;
     Log("P10 lens %llu %d %u %u %u cam=%u",now,tick,dst.fleet,dst.ship,dst.system,change.after.current_system_id);

     helm::Leg leg{};
     if(trip.tail&&lane::action&&leg43::shot(leg,false)&&leg.action==lane::action&&
        leg.x==lane::goalX&&leg.y==lane::goalY&&lane::control(f)&&!ctl.suspended){
       leg43::receipt=leg;
       const auto arrivalSerial=trip.serial;
       if(leg43::own()&&passage.continueTail(ctl,actual,leg,tick)){
        heading::arrival={leg,arrivalSerial};
        tail=false;lane::reset();scanDue=true;
        status("arrival",L"已抵达 | 继续驾驶",dst.ship);
        Log("P10 landed %llu %d %u %u %u cam=%u held=0 tail=owned",now,tick,dst.fleet,dst.ship,dst.system,change.after.current_system_id);
        return;
       }
       leg43::receipt={};
     }
     status("tail",L"抵达 | 等待原版航段结束",dst.ship);
     return;
    }
    if(passage.resume(ctl,actual,idle)){
     tail=false;lane::reset();scanDue=true;
     status("arrival",L"已抵达 | 继续驾驶",dst.ship);
     Log("P10 landed %llu %d %u %u %u cam=%u held=%u",now,tick,dst.fleet,dst.ship,dst.system,snap.current_system_id,ctl.course.keys.down);
    }
  }
 }else if(ok&&bound.same(actual)&&hull42::viewer->riding()&&ctl.active()&&!paused&&focus&&!typing&&!ime){
  if(scanDue && take43::current()==bound.fleet){
   scanDue=false;
   if(!take43::post(Action::scan,bound))status("scan",L"未能提交航道扫描",bound.ship);
  }
  auto ship=leg43::object(ops,0x335a1c8,bound.ship,24);
  long long sx{},sy{},vx{},vy{};
  if(ship&&get(ship+0xab0,sx)&&get(ship+0xab8,sy)&&get(ship+0xad8,vx)&&get(ship+0xae0,vy)){
   Position pos{sx/1e5,sy/1e5};
   if(!tracked){
    std::vector<Mouth> lanes;
    for(auto lane:lane::exits(bound))if(lane.allowed){
     lanes.push_back(byResolution(lane,72));
    }
    if(!lanes.empty()){
     flight.seed(bound,pos,tick,lanes,returnFrom);tracked=true;
     Log("P10 armed %llu %u %u",now,bound.system,unsigned(lanes.size()));
    }
   }
   if(steering && (guidance.lane!=~0u||requested!=~0u)){
    guidance.abort(passage,requested!=~0u?requested:guidance.lane);
    Log("P10 cancel %llu %d %u",now,tick,guidance.veto);
    status("manual",L"已脱离引导 | 手动驾驶",bound.ship);
   }
   if(tracked&&tick==flight.tick&&guidance.lane!=~0u)hudName.keep=true;
   if(tracked&&tick!=flight.tick){
    auto priorGuide=guidance.lane;
    correction=guidance.update(passage,pos,{vx/1e5,vy/1e5},steering,ctl.course.launched);
    if(!ctl.course.launched||ctl.course.count||ctl.course.slowed||ctl.course.speedPending||ctl.course.keys.down&helm::brake)correction=0;
    if(priorGuide!=guidance.lane&&guidance.lane!=~0u){
     Log("P10 guide %llu %d %u",now,tick,guidance.lane);
     status("guide",L"航道引导 | A/D 脱离 | 目标星系",guidance.lane);
    }
    if(guidance.lane!=~0u){
      for(auto& gate:flight.gates)if(gate.mouth.to==guidance.lane){
       auto m=gate.mouth;
       hudName.show(guidance.lane,fade(m,m.local(pos).x));
      }
    }
    unsigned hint=~0u;
    auto before=requested;passage.observe(actual,pos,tick,hint,ctl.course.launched);
    if(requested!=~0u&&(steering||guidance.veto==requested))guidance.abort(passage,requested);
    if(hint==guidance.veto)hint=~0u;
    if(hint!=shown){
     shown=hint;
     if(hint!=~0u)status("approach",L"接近航道 | 前方星系",hint);
     else status("helm",L"驾驶中",bound.ship);
    }
    if(before!=requested&&requested!=~0u){
     Log("P10 cross %llu %d %u %u %.5f %.5f",now,tick,bound.system,requested,pos.x,pos.y);
    }
    Log("P10 hull %llu %d %u %.5f %.5f %lld %lld %u %u",now,tick,bound.system,pos.x,pos.y,vx,vy,snap.current_system_id,hint);
   }
   if(requested!=~0u&&!steering&&!ctl.course.speedPending&&!ctl.course.pending){
    hudName.keep=false;auto to=requested;bool submitted=passage.dispatch(bound,lane::submit);
    Log("P10 submit %llu %u %d",now,to,int(submitted));
    requested=~0u;guidance.abort(passage,to);
    if(submitted){
     journey=true;
     if(!take43::post(Action::first,bound)){lane::cancel(trip);journey=false;trip={};}
     else status("cross",L"正在确认航道",trip.to);
    }else status("rejected",L"无法通行 | 可继续驾驶",bound.ship);
   }
  }else{tracked=false;requested=~0u;}
 }else{tracked=false;requested=~0u;}
