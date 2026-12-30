// SPDX-License-Identifier: MPL-2.0
#include "members.h"
namespace leg43 {
helm::Members members;
using namespace camera_462;
helm::Leg receipt{};
helm::Seat seat{};
uint64_t revision=0, records=0;
uintptr_t object(LiveCameraOps& ops,uintptr_t db,unsigned ref,unsigned offset){
 if(ref==~0u)return 0;
 uintptr_t t=0,a=0,v=0;unsigned found=~0u;
 auto& r=ops.reader();
 return r.Read(ops.module_base()+db,t)&&t&&r.Read(t+24,a)&&a&&
  r.Read(a+16ull*(ref&0xffffffu)+8,v)&&v&&r.Read(v+offset,found)&&found==ref?v:0;
}
bool localOwner(LiveCameraOps& ops,uintptr_t f){
 auto local=g_game->LocalObservedCountry();
 unsigned owner{};
 return f&&local&&ops.reader().Read(f+0x44c,owner)&&owner!=~0u&&owner==g_game->CountryId(local);
}
bool localFleet(unsigned fleet){
 if(!valid())return false;
 LiveCameraOps ops{*g_game};
 return localOwner(ops,object(ops,0x3357ba0,fleet,48));
}
helm::Seat resolve(unsigned ship){
 helm::Seat result{};
 if(!g_game||!valid()||!g_game->CurrentGameState())return result;
 LiveCameraOps ops{*g_game};
 auto word=[&](uintptr_t p){unsigned v=~0u;return ops.reader().Read(p,v)?v:~0u;};
 auto s=object(ops,0x335a1c8,ship,24);if(!s)return result;
 auto fid=word(s+0xa58),system=word(s+0xac8);
 auto f=object(ops,0x3357ba0,fid,48);
 if(!f||!word(f+0x32c)||word(f+0x32c)==~0u||!localOwner(ops,f)||word(f+0x5a8)!=system||system==~0u)return result;
 return {(uintptr_t)g_game->CurrentGameState(),fid,ship,system};
}
void probe(const mis_trigger::EventScopeHeader* scope){
 if(!scope)return;
 auto a=resolve(scope->object_id);
 Log("H43 probe %llu %u %u %u %u\n",scope->scope_type,scope->object_id,a.fleet,a.ship,a.system);
}
void take(helm::Seat a){
 LiveCameraOps ops{*g_game};
 auto f=object(ops,0x3357ba0,a.fleet,48);
 auto zero=[&](uintptr_t p){unsigned v=~0u;return ops.reader().Read(p,v)&&!v;};
 uintptr_t o=0;unsigned short kind=0;
 if(!f||!zero(f+0x2e4)||!zero(f+0x1224)||!ops.reader().Read(f+0x2c8,o)||
    (o&&(!ops.reader().Read(o+24,kind)||kind)))return;
 unsigned total{};
 if(!ops.reader().Read(f+0x32c,total))return;
 Log("M51 candidate %u %u %u",a.fleet,a.ship,total);
 if(!members.add(a,total))return;
 a=members.choice;
 if(!a.same(resolve(a.ship)))return;
 members.choice={};
 heading::reset();seat=a;receipt={};++revision;
 Log("H43 grant %llu %u %u %u %llu\n",GetTickCount64(),a.fleet,a.ship,a.system,revision);
}
void release(const mis_trigger::EventScopeHeader* scope){
 if(scope&&scope->scope_type==64&&scope->object_id==seat.fleet){heading::reset();seat={};receipt={};++revision;}
}

bool shot(helm::Leg& leg, bool check){
 using namespace camera_462;
 if(!g_game||!valid())return false;
 LiveCameraOps ops{*g_game};
 auto get=[&](uintptr_t p,auto& v){return ops.reader().Read(p,v);};
 if(!seat.same(resolve(seat.ship)))return false;
 auto f=object(ops,0x3357ba0,seat.fleet,48),s=object(ops,0x335a1c8,seat.ship,24);
 auto word=[&](uintptr_t p){unsigned v=~0u;return get(p,v)?v:~0u;};
 uintptr_t arr=0,act=0,vt=0,o=0;
 leg.world=(uintptr_t)g_game->CurrentGameState();
 if(!leg.world||!f||!s||
    word(f+0x2e4)||word(f+0x1224)!=1||!get(f+0x1218,arr)||!arr||
    !get(arr,act)||!act||!get(act,vt)||vt!=ops.module_base()+0x25d4478||
    !get(act+0x18,leg.x)||!get(act+0x20,leg.y)||word(act+0x30)!=seat.system)return false;
 leg.fleet=seat.fleet;leg.ship=seat.ship;leg.system=seat.system;leg.action=act;
 if(!check)return true;
 long long x=0,y=0;
 if(!get(f+0x2c8,o)||!o||word(o+24)!=11533||word(o+80)!=seat.system||
    !get(o+56,x)||!get(o+64,y))return false;
 return receipt.owns(leg,word(f+0x1224),word(f+0x2e4),true,x,y);
}
#include "native_receipt.inc"
bool own(){helm::Leg actual;return heading::confirmed.id?nativeOwned():shot(actual,true);}
}
