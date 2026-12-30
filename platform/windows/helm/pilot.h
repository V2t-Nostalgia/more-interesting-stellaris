// SPDX-License-Identifier: MPL-2.0
#include "bearing.h"
#include "course.h"
#pragma once
#include "control.h"
#include "owned.inc"
#include "lane.inc"
#include "fly.inc"
#include "take.inc"
#include "guide.h"
#include "deck.h"
#include "plugins/camera/look.h"
#include "ship.inc"
#include "caption.inc"
namespace drive24 {
static helm::passage::Crossing passage;
static helm::passage::Guide guidance;
static unsigned shown=~0u;
static bool tracked=false,scanDue=false;
static std::wstring oldTitle;
WNDPROC prev=nullptr;
HWND win=nullptr;

bool typing=true,ime=false,ready=false;
int denied=0;
void status(const char* reason,const wchar_t* label,unsigned ship=~0u){
 if(!win)return;
 wchar_t line[260]{};
 if(ship==~0u)swprintf_s(line,L"Stellaris | %s",label);
 else if(leg43::members.picking)swprintf_s(line,L"Stellaris | %s | 船 #%u",label,ship);
 else swprintf_s(line,L"Stellaris | %s #%u  |  WASD  |  F8 交还地图",label,ship);
 SetWindowTextW(win,line);
 Log("H43 state %llu %s %u\n",GetTickCount64(),reason,ship);
}

helm::Seat bound;

bool breakTurn=false;

using take43::Action;
bool hidden=false,passF8=false;
unsigned requestedFleet=~0u;
void reject(const mis_trigger::EventScopeHeader* s,int reason){
 if(session->control.request.pending&&s->scope_type==64&&s->object_id==requestedFleet)denied=reason;
}
#include "handoff.inc"
Handoff handoff;

struct Panel {
 take43::Gui gui;
 bool active{},owned{};
 void update(bool want){
  if(!want&&!active)return;
  auto state=gui.read();
  if(!state)return;
  hidden=*state;
  if(!hidden)owned=false;
  if(want==active)return;
  if((want&&!hidden)||(!want&&owned&&hidden)){
   gui.flip();
   auto after=gui.read();
   if(!after||*after==*state)return;
   hidden=*after;
   owned=want;
   heading::trace("route=native event=hud hidden=%d",int(hidden));
  }
  active=want;
 }
} panel;

bool focus=true,dragging=false,settle_guard=false;
unsigned candidateFleet=~0u,selected=~0u;
ULONGLONG stamp=0;
bool tail=false;
void drop(const char* why,const wchar_t* label,bool cameraFailed=false){
 const bool wasDriving=cameraFailed||session->control.driving();
 if(wasDriving||session->control.waiting())status(why,label);
 heading::reset();
 if(wasDriving&&bound.same(leg43::seat))
  handoff.begin(bound,leg43::revision,cameraFailed);
 session->control.cancel();dragging=breakTurn=settle_guard=false;
 ready=false;
}

void checkSelection(){
 auto& ctl=session->control;
 auto& members=leg43::members;
 if(!members.picking&&!ctl.request.pending)return;
 const auto fleet=take43::current();
 if(ctl.request.pending&&fleet!=requestedFleet){
  members={};drop("selection",L"地图 | 选择已变，请重新选船");
 }else if(members.picking&&members.choice.fleet!=fleet){
  members={};status("selection",L"地图 | 选择已变，单选空闲舰队后按 F8");
 }
}
void suspend43(const char* why,const wchar_t* label){
 dragging=false;
 if(session->control.waiting()){
  session->control.course.clear_input();
  session->control.captured=0;
  return;
 }
 if(!session->control.driving()||session->control.suspended)return;
 Log("H43 suspend %llu %s held=%u taps=%u pending=%d",GetTickCount64(),why,session->control.course.keys.down,session->control.course.count,int(session->control.course.pending));
 session->control.suspend(true);
 status(why,label);
}
LRESULT CALLBACK proc(HWND h,UINT msg,WPARAM w,LPARAM l){
 if(!session||GetCurrentThreadId()!=owner||!valid())return CallWindowProcW(prev,h,msg,w,l);
 if(msg==WM_KILLFOCUS||(msg==WM_ACTIVATEAPP&&!w)){
    focus=false;suspend43("focus",L"驾驶挂起 | 回到游戏后重新按键");
 }
 if(msg==WM_SETFOCUS||(msg==WM_ACTIVATEAPP&&w))focus=true;
 if(msg==WM_IME_STARTCOMPOSITION){ime=true;suspend43("text",L"驾驶挂起 | 结束输入后重新按键");}
 if(msg==WM_IME_ENDCOMPOSITION)ime=false;
 if(msg==WM_CANCELMODE||msg==WM_CAPTURECHANGED)dragging=false;
 if(msg==WM_KEYDOWN&&w==VK_ESCAPE){
  if(!session->control.driving()||(!hidden&&!settle_guard))candidateFleet=selected=~0u;
 }
 static int dx=0,dy=0;
 if(session->control.driving()&&!session->control.suspended&&focus&&!typing&&!ime){
    auto& look=hull42::look;
    int x=short(LOWORD(l)),y=short(HIWORD(l));
    if((hidden||settle_guard)&&(msg==WM_LBUTTONDOWN||msg==WM_LBUTTONUP||msg==WM_LBUTTONDBLCLK)){
      if(msg==WM_LBUTTONDOWN)Log("H43 blank %llu\n",GetTickCount64());
      return 0;
    }
    if(msg==WM_MBUTTONDOWN){dx=x;dy=y;dragging=true;return 0;}
    if(msg==WM_MBUTTONUP){dragging=false;return 0;}
    if(msg==WM_MOUSEMOVE&&dragging){
     if(!(w&MK_MBUTTON)){dragging=false;}
     else{
      session->control.drag(look,float(x-dx),float(y-dy));
      Log("H43 drag %llu %d %d\n",GetTickCount64(),x-dx,y-dy);
      dx=x;dy=y;return 0;
     }
    }
    if(msg==WM_MOUSEWHEEL){
     session->control.wheel(look,float(short(HIWORD(w)))/120.f);
     Log("H43 wheel %llu %d\n",GetTickCount64(),int(short(HIWORD(w))));return 0;
    }
    if((msg==WM_KEYDOWN||msg==WM_KEYUP)&&w==VK_HOME){
     if(msg==WM_KEYDOWN&&!(l&(1LL<<30))){session->control.home(look,GetTickCount64());Log("H43 home %llu\n",GetTickCount64());}
     return 0;
    }
 }
 if((msg==WM_KEYDOWN||msg==WM_KEYUP)&&focus&&!typing&&!ime){
  bool dn=msg==WM_KEYDOWN, rep=(l&(1LL<<30))!=0;
  if((!rep||!dn)&&(w==VK_F8||w=='W'||w=='S'||w=='A'||w=='D'))
   Log("H43 key %llu %u %d %d %d %d\n",GetTickCount64(),unsigned(w),int(dn),int(GetKeyState(int(w))<0),int(GetForegroundWindow()==h),int(session->control.driving()));
  if(dn&&!rep)checkSelection();
  if(leg43::members.picking && (w==VK_LEFT||w==VK_RIGHT||w==VK_ESCAPE)){
    if(dn&&!rep){
     if(w==VK_ESCAPE){leg43::members={};status("cancel",L"地图");}
     else {leg43::members.step(w==VK_RIGHT);status("choose",L"左右选择 F8确认 Esc取消",leg43::members.choice.ship);}
    }
    return 0;
  }
  if(w==VK_F8){
   if(dn&&!rep)passF8=false;
   if(passF8){
    if(!dn)passF8=false;
    return CallWindowProcW(prev,h,msg,w,l);
   }
   if(dn&&!rep){
    if(handoff.queued||session->control.waiting())return 0;
    if(!session->control.driving()){
     requestedFleet=take43::current();
     if(requestedFleet==take43::none){
      passF8=true;
      status("select",L"地图 | 请单选己方空闲舰队");
      return CallWindowProcW(prev,h,msg,w,l);
     }
     handoff={};
    }
    if(!hull42::viewer->toggle()){Log("Joint blocked F8 %llu film=%d",GetTickCount64(),int(hull42::viewer->filming()));return 0;}
    if(session->control.quit){
     handoff.begin(bound,leg43::revision);
     session->control.cancel();
     heading::reset();dragging=settle_guard=false;
     lane::reset();passage={};guidance={};tracked=scanDue=breakTurn=false;
     status("leaving",L"地图 | 本地已退出，交还未确认");
    }
    if(session->control.ask)status("wait",L"地图 | 正在确认选中舰队，请等待接管");
    Log("H43 switch %llu %d %d\n",GetTickCount64(),int(session->control.course.keys.engaged),int(session->control.quit));
   }
   return 0;
  }
  if(session->control.driving()||session->control.waiting()){
   unsigned bit=w=='W'?1:w=='S'?2:w=='A'?4:w=='D'?8:0;
   if(session->control.action(bit,dn,rep)){
    if(dn&&!rep&&(bit==helm::left||bit==helm::right))breakTurn=true;
    if(!dn||!rep)heading::trace("key=%u down=%d",bit,int(dn));
    if(dn&&!rep)Log("H43 press %llu %u queued=%u pending=%d\n",GetTickCount64(),bit,session->control.course.count,int(session->control.course.pending));
    Log("H43 edge %llu %u %d %u\n",GetTickCount64(),bit,int(dn),session->control.course.keys.down);
    return 0;
   }
   if(bit)Log("H43 pass %llu %u %d %d %d",GetTickCount64(),bit,int(dn),int(rep),int(session->control.suspended));
  }
 }
 return CallWindowProcW(prev,h,msg,w,l);
}
BOOL CALLBACK find(HWND h,LPARAM){
 RECT r{};
 if(IsWindowVisible(h)&&GetClientRect(h,&r)&&r.right>0&&r.bottom>0&&!GetWindow(h,GW_OWNER)&&!(GetWindowLongPtrW(h,GWL_EXSTYLE)&WS_EX_TOOLWINDOW)){
 win=h;return FALSE;}
 return TRUE;
}
}
void pilot24(){
 using namespace drive24;
 using namespace camera_462;
 if(!valid())return;
 if(handoff.queued){
  handoff.sent=true;
  if(!handoff.current(leg43::seat,leg43::revision)||!take43::post(Action::leave,handoff.seat)){
   handoff={};status("unconfirmed",L"地图 | 交还未提交，请检查舰队");
  }else handoff.queued=false;
 }
 if(hull42::viewer->filming())return;
 checkSelection();

 if(candidateFleet!=~0u&&leg43::localFleet(candidateFleet))selected=candidateFleet;
 candidateFleet=~0u;
 LiveCameraOps ops{*g_game};
 std::uintptr_t id=0; std::string err; CameraSnapshot snap{};
 if(!ReadCameraSnapshot(ops.reader(),ops.module_base(),ops.idler_vtable_rva(),id,snap,err))return;
 auto base=ops.module_base();
 uintptr_t gui=0,receiver=0,kb=0;
 typing=!ops.reader().Read(base+0x339b5a8,gui)||!gui||!ops.reader().Read(gui+0x300,receiver)||receiver;
 if(typing)suspend43("text",L"驾驶挂起 | 关闭输入框后重新按键");
 if(!win){
  EnumThreadWindows(GetCurrentThreadId(),find,0);
  if(!win)return;
  oldTitle.resize(GetWindowTextLengthW(win)+1);GetWindowTextW(win,oldTitle.data(),int(oldTitle.size()));oldTitle.resize(wcslen(oldTitle.c_str()));
  prev=(WNDPROC)SetWindowLongPtrW(win,GWLP_WNDPROC,(LONG_PTR)proc);
  if(!prev){win=nullptr;return;}
  status("map",L"地图 | 空格走时，单选空闲舰队，F8 驾驶");
  Log("P24 installed %d\n",int(prev!=nullptr));
 }
 auto now=GetTickCount64();
 auto get=[&](uintptr_t a,auto& v){return ops.reader().Read(a,v);};
 auto target=leg43::seat;
 auto actual=leg43::resolve(target.ship);
 auto f=leg43::object(ops,0x3357ba0,target.fleet,48);
 auto gs=(uintptr_t)g_game->CurrentGameState(); if(!gs)return;
 auto read32=[&](uintptr_t a){int v=-1;(void)get(a,v);return v;};
 uintptr_t o=0;
 bool safe=valid();
 bool ok=safe&&target.same(actual)&&f&&read32(f+0x2e4)==0&&unsigned(read32(f+0x1224))<=1&&get(f+0x2c8,o);
 int tick=read32(gs+196)*10+read32(gs+8);
 unsigned char paused=1;(void)get(id+0x594,paused);
 unsigned short kind=0;if(o)(void)get(o+24,kind);

 bool idle=ok&&!kind&&!read32(f+0x1224);
 bool point=ok&&kind==11533&&unsigned(read32(o+80))==target.system;
 if(point&&session->control.driving()&&bound.same(actual))leg43::acceptNative();
 ready=safe&&focus&&!typing&&!ime&&!paused;
 if(session->control.ask)Log("H43 gate %llu safe=%d typing=%d ime=%d paused=%d hidden=%d\n",now,int(safe),int(typing),int(ime),int(paused),int(hidden));
 static bool first=true;
 if(first&&safe&&!typing){first=false;status("start",L"地图 | 空格走时，单选空闲舰队，F8 驾驶");}
 if(session->control.ask&&!ready){
  session->control.ask=false;
  if(paused)status("paused",L"地图 | 已暂停，按空格开始走时，再按 F8");
  else if(!safe)status("unsafe",L"地图 | 等待当前世界就绪后再按 F8");
  else status("transition",L"地图 | 等待界面恢复，重新选船按 F8");
 }
 #include "drive.inc"
 if(!safe)drop("world",L"地图 | 当前世界或会话已改变");
 if(!journey&&session->control.driving()&&(!ok||!bound.same(actual)||(kind&&!point)))
    drop("order",L"地图 | 船况或任务已变，保留原单");
 if(session->control.driving()&&selected!=~0u&&selected!=bound.fleet){
    Log("H43 changed %llu %u %u\n",now,bound.fleet,selected);
    drop("selection",L"地图 | 已改选舰队，F8 请求接管");
 }
 if(paused)suspend43("pause",L"驾驶挂起 | 空格继续后重新按键");
 if(session->control.suspended&&!paused&&focus&&!typing&&!ime&&ok&&session->resume(bound,actual,idle,point&&leg43::own())){
    Log("H43 resumed %llu held=%u taps=%u",now,session->control.course.keys.down,session->control.course.count);
    if(hull42::viewer->riding())status("resume",L"已恢复驾驶 | 松开旧键，重新按方向键",bound.ship);
 }
 if(session->control.ask&&ready){
  if(requestedFleet==take43::none||take43::current()!=requestedFleet){
   drop("select",L"地图 | 选择已变，请单选己方空闲舰队");return;
  }
  selected=requestedFleet;
  heading::trace("route=native event=take_request fleet=%u dispatch=named_button",selected);
  session->control.ask=false;denied=0;leg43::members.begin();session->control.request.begin(leg43::revision);
  if(auto reason=take43::send(Action::take,requestedFleet)){
   heading::trace("route=native event=take_rejected fleet=%u dispatch=named_button reason=%s",requestedFleet,reason);
   leg43::members={};drop("unconfirmed",L"地图 | 接管未提交，请检查选择和驾驶组件");return;
  }
  heading::trace("route=native event=take_dispatched fleet=%u dispatch=named_button",requestedFleet);

  return;
 }
 if(session->control.request.pending&&leg43::members.picking){
  session->control.cancel();status("choose",L"左右选择 F8确认 Esc取消",leg43::members.choice.ship);
 }
 if(session->control.request.pending&&denied){
  if(denied==1)status("busy",L"地图 | 船正忙，等原单完成或另选空闲船后按 F8");
  else status("wrong",L"地图 | 需单选己方非战斗舰队，再按 F8");
  heading::trace("route=take event=unconfirmed fleet=%u denied=%d",requestedFleet,denied);
  leg43::members={};session->control.cancel();Log("H43 refused %llu\n",now);}
 bool reply=session->control.request.pending&&leg43::revision!=session->control.request.seen;
 if(session->control.grant(leg43::revision,target,actual,idle)){
  if(!ready)ctl.suspend(true);
  handoff={};settle_guard=true;dragging=false;selected=target.fleet;bound=target;
  hull42::start={};
  if(snap.current_system_id!=target.system){
   CameraObserverRequest req{};req.scope="follow42";req.kind=CameraTargetKind::kShip;
   req.target_id=target.ship;req.focus_follow=false;
   auto result=ApplyObserverCamera(ops,hull42::start,req);
   if(!result.ok){drop("view",L"地图 | 镜头不可用，未接管",true);return;}
   auto pose=result.after.current;pose.zoom=7900;pose.pitch=1.12f;pose.yaw=0;
   ops.WriteCameraPose(id+kIdlerCameraOffset,pose,pose,std::nullopt,std::nullopt);
   hull42::start.last.target=pose;
   ops.UpdateInternalCamera(id+kIdlerCameraOffset);ops.UpdateClipPlanes(id+kIdlerCameraOffset);
  }
 }
 else if(reply)status("changed",L"地图 | 船况变化，请重新选空闲船后按 F8");
 unsigned short serial=65535;
 bool own=false,coast=false;
 if(!journey&&ctl.driving()){
  if(point&&!get(o+18,serial)){drop("invalid",L"地图 | 航单失效");return;}
  own=point&&leg43::own();

  long long gx=0,gy=0;
  coast=point&&!own&&!heading::confirmed.id&&!read32(f+0x1224)&&session->control.course.launched&&
    get(o+56,gx)&&get(o+64,gy)&&gx==leg43::receipt.x&&gy==leg43::receipt.y;
  if(point&&!own&&!coast){
   Log("H43 foreign %llu %u\n",now,unsigned(serial));
   drop("native",L"地图 | 已接受原版新命令");
  }
 }
 if(!freeze&&!paused&&focus&&!typing&&!ime){
   if(hull42::start.captured){
    hull42::View view{ops,id,snap,ok};
    if(!ctl.driving()){
     view.restore(hull42::start);hull42::start={};
    }else{
     float x{},z{};
     if(snap.current_system_id!=bound.system||!view.owned_visible(bound.ship)||!view.bow(bound.ship,x,z))return;
    }
   }

   const bool driving=ctl.driving(),riding=hull42::viewer->riding();
   hull42::ride(ops,id,snap,ok,driving);
   if(driving&&!hull42::viewer->riding()){
    drop("camera",riding?L"地图 | 失去观察对象":L"地图 | 镜头不可用，未接管",true);
   }else if(driving&&!riding){
    heading::trace("route=take event=take_confirmed fleet=%u ship=%u",bound.fleet,bound.ship);
    status("helm",L"已接管舰船",bound.ship);
    Log("H43 seated %llu %u %u\n",now,bound.fleet,bound.ship);
   }
 }
 if(focus&&!typing&&!ime){
  panel.update(ctl.driving()&&hull42::viewer->riding()&&!ctl.quit&&!paused);
  if(panel.active)settle_guard=false;
 }
 auto speed=[&](Action action){
  ctl.course.speedPending=true;
  if(!take43::post(action,bound)){
   ctl.course.speedPending=false;ctl.course.clear_input();
   status("speed",L"速度指令未提交",bound.ship);
  }
 };

 if(journey&&trip.state==State::pending&&!lane::committed&&!lane::issued&&
    ready&&ctl.active()&&point&&bound.same(actual)&&!ctl.course.speedPending&&
    ctl.course.count&&ctl.course.taps[0]==helm::brake&&leg43::own()){
  ctl.course.pop();
  if(!ctl.course.slowed)speed(Action::slow);
 }
 if(!journey&&ctl.driving()&&hull42::viewer->riding()){
  if(session->control.active()&&session->control.course.pending&&coast&&serial==session->control.course.previous&&!tail){
   tail=true;Log("H43 tail %llu %u\n",now,unsigned(serial));
  }
  auto retry=session->control.active()?session->control.course.retired(idle,stamp==leg43::records,tail,tick):helm::Button::none;

  if(heading::pending.id)ctl.course.pending=true;
  if(retry!=helm::Button::none)Log("H43 retire %llu %u\n",now,unsigned(retry));
  bool defer=false;
  if(own && session->control.course.count && retry==helm::Button::none){
   auto vessel=leg43::object(ops,0x335a1c8,bound.ship,24);
   long long px{},py{};
   if(vessel && get(vessel+0xab0,px) && get(vessel+0xab8,py))
    defer=session->deferTurn(own,(double(px)-leg43::receipt.x)/1e5,(double(py)-leg43::receipt.y)/1e5);
   if(defer)Log("H43 defer %llu %u",now,unsigned(serial));
  }
  if(!heading::pending.id||retry!=helm::Button::none){
   #include "../../../../dispatch.inc"
  }
 }
}
void deckTake(const mis_trigger::EventScopeHeader* scope){
 using namespace drive24;
 if(!scope||scope->scope_type!=8)return;
 auto candidate=leg43::resolve(scope->object_id);
 if(!candidate.valid())return;
 bool pending=session->control.request.pending;
 if(pending&&candidate.fleet!=requestedFleet)return;
 if(take43::current()!=candidate.fleet)return;
 if(!helm_deck::receive(*hull42::viewer,ready,leg43::revision))return;
 if(!pending){requestedFleet=candidate.fleet;leg43::members.begin();denied=0;}
 Log("Deck request %llu %d\n",GetTickCount64(),int(pending));
 leg43::take(candidate);
}
