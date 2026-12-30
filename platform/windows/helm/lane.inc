// SPDX-License-Identifier: MPL-2.0
#include "lane.h"
namespace lane {
static Seat scan;
static std::vector<Exit> routes;
static Trip pending;
static bool issued,listening,committed;
static unsigned preview=~0u;
static uintptr_t action;
static long long goalX,goalY;
void cancel(Trip& t){
 if(t.state==State::pending&&!issued&&!committed&&pending.seat.same(t.seat)&&pending.to==t.to){
  preview=~0u;pending={};t.state=State::rejected;
 }
}
static void reset(){preview=~0u;listening=false;scan={};routes.clear();pending={};committed=issued=false;}
static bool control(uintptr_t f){
 auto c=g_game->LocalObservedCountry();
 return c&&f&&g_game->FleetControllerRef(reinterpret_cast<void*>(f))==g_game->CountryId(c);
}
static unsigned origin(unsigned star){
 if(!valid())return ~0u;
 LiveCameraOps ops{*g_game};
 auto row=kSelectables[kSelectablePlanet];
 auto obj=ResolveDatabaseObject(ops.reader(),ops.module_base(),row.database_rva,row.null_rva,row.id_offset,star);
 return obj?ops.SystemOf(obj+row.selectable_offset):~0u;
}
static uintptr_t adjacent(LiveCameraOps& ops,unsigned src,unsigned dst){
 auto system=leg43::object(ops,0x335a398,src,8);
 auto& r=ops.reader();
 uintptr_t lanes{}; unsigned count{};
 if(!system||src==dst||!r.Read(system+0x650,lanes)||!lanes||!r.Read(system+0x65c,count)||count>0xffffff)return 0;
 for(unsigned i=0;i<count;i++){
  unsigned id;
  if(!r.Read(lanes+32ull*i+8,id))return 0;
  if(id==dst)return system;
 }
 return 0;
}
static void observe(unsigned star,bool allowed){
 auto a=leg43::seat;
 auto dst=origin(star);
 if(!a.same(leg43::resolve(a.ship))||dst==~0u)return;
 LiveCameraOps ops{*g_game};
 auto sys=adjacent(ops,a.system,dst);
 if(!sys||!adjacent(ops,dst,a.system))return;
 struct Coord{uintptr_t vt;long long x,y,z;unsigned system,pad;};
 Coord src{ops.module_base()+0x2534610,0,0,0,dst,0},out{};
 const auto& calc=g_game->profile().move_fleet.calculate_ftl_point_with;
 if(!g_game->VerifyAnchor(calc))return;
 g_game->FunctionAt<void(*)(uintptr_t,Coord*,const Coord*)>(calc.offset)(sys,&out,&src);
 double x=out.x/1e5,y=out.y/1e5,r=std::hypot(x,y);
 Log("L49 exit %u %u %.5f %.5f allowed=%d origin=%u",a.system,dst,x,y,int(allowed),out.system);
 if(out.vt!=src.vt||out.system!=a.system||!r)return;
 if(!scan.same(a)){routes.clear();scan=a;}
 for(auto& e:routes)if(e.to==dst)return;
 routes.push_back({a.system,dst,x,y,x/r,y/r,allowed});
}
std::vector<Exit> exits(Seat a){
 if(!valid()||!a.same(scan)||!a.same(leg43::seat)||!a.same(leg43::resolve(a.ship)))return {};
 LiveCameraOps ops{*g_game};
 if(!control(leg43::object(ops,0x3357ba0,a.fleet,48)))return {};
 return routes;
}
static bool freeOrOwn(Seat a){
 if(!valid()||!a.same(leg43::seat)||!a.same(leg43::resolve(a.ship)))return false;
 LiveCameraOps ops{*g_game};
 auto f=leg43::object(ops,0x3357ba0,a.fleet,48);
 uintptr_t o{};unsigned actions{},queued{};unsigned short kind{};
 auto& r=ops.reader();
 return control(f)&&r.Read(f+0x2e4,queued)&&!queued&&r.Read(f+0x1224,actions)&&r.Read(f+0x2c8,o)&&
 (!o||r.Read(o+24,kind))&&((!kind&&!actions)||leg43::own());
}
bool submit(Trip& t,Seat a,unsigned dest){
 if(t.seat.valid()||pending.seat.valid()||!freeOrOwn(a))return false;
 for(auto e:exits(a))if(e.to==dest&&e.allowed){
  LiveCameraOps ops{*g_game};
  if(!adjacent(ops,a.system,dest))return false;
  preview=~0u;committed=issued=false;pending=t={a,dest,State::pending};return true;
 }
 return false;
}
static void finish(unsigned fleet,bool ok){
 if(!committed||!pending.seat.valid()||pending.seat.fleet!=fleet)return;
 if(ok){
  LiveCameraOps ops{*g_game};
  auto f=leg43::object(ops,0x3357ba0,fleet,48);
  auto& r=ops.reader();
  uintptr_t arr{},vt{};unsigned dest{},n{};
  issued=control(f)&&r.Read(f+0x1224,n)&&n==1&&r.Read(f+0x1218,arr)&&arr&&r.Read(arr,action)&&action&&
   r.Read(action,vt)&&vt==ops.module_base()+0x25d4478&&r.Read(action+0x30,dest)&&dest==pending.to&&
   r.Read(action+0x18,goalX)&&r.Read(action+0x20,goalY);
  Log("L49 action %d goal=%u %lld %lld",int(issued),dest,goalX,goalY);
  if(!issued)pending={};
 }
 else if(!issued)pending={};
}
State poll(Trip& t){
 auto a=t.seat;
 if(!valid()||!a.valid()||a.world!=(uintptr_t)g_game->CurrentGameState())return t.state=State::rejected;
 if(t.state==State::pending){
  if(!pending.seat.same(a)||pending.to!=t.to)return t.state=State::rejected;
  if(!issued)return t.state;
 }
 LiveCameraOps ops{*g_game};
 auto f=leg43::object(ops,0x3357ba0,a.fleet,48),s=leg43::object(ops,0x335a1c8,a.ship,24);
 auto& r=ops.reader();auto word=[&](uintptr_t p){unsigned v{};return r.Read(p,v)?v:~0u;};
 uintptr_t o{};unsigned short kind{},serial{};
 if(!control(f)||!s||word(s+0xa58)!=a.fleet||!r.Read(f+0x2c8,o)||(o&&(!r.Read(o+24,kind)||!r.Read(o+18,serial))))return t.state=State::replaced;
 unsigned fs=word(f+0x5a8),ss=word(s+0xac8),phase=word(f+0x690),dest=kind?word(o+80):~0u;
 unsigned actions=word(f+0x1224);
 long long x{},y{};
 bool match=kind==11533&&dest==t.to&&r.Read(o+56,x)&&r.Read(o+64,y)&&x==goalX&&y==goalY;
 uintptr_t arr{},act{};
 if((actions&&(!r.Read(f+0x1218,arr)||!arr||!r.Read(arr,act)||act!=action))||(kind&&!match)){
  pending={};return t.state=State::replaced;
 }
 if(!actions&&!kind&&t.serial==~0u){pending={};return t.state=State::rejected;}
 static unsigned last[5]{};
 if(last[0]!=fs||last[1]!=ss||last[2]!=phase||last[3]!=kind||last[4]!=actions){
  last[0]=fs;last[1]=ss;last[2]=phase;last[3]=kind;last[4]=actions;
  Log("L49 read %llu f=%u s=%u fs=%u ss=%u phase=%u kind=%u serial=%u dest=%u actions=%u",GetTickCount64(),a.fleet,a.ship,fs,ss,phase,kind,serial,dest,actions);
 }
 if(match&&t.serial==~0u){t.serial=serial;pending={};}
 if(word(f+0x2e4)||actions>1||(t.serial!=~0u&&kind&&(!match||serial!=t.serial)))return t.state=State::replaced;
 if(t.serial==~0u)return t.state;
 if(fs==t.to&&ss==t.to&&phase!=4){t.tail=kind||actions;return t.state=State::arrived;}
 if(!match)return t.state=State::replaced;
 return t.state=phase==4?State::transit:State::accepted;
}
}
