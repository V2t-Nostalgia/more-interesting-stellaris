// SPDX-License-Identifier: MPL-2.0
#define MIS_BUILD_PLUGIN
#define MIS_JOINT_HELM
#include <windows.h>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <filesystem>
#include <array>
#include <optional>
#include <string>
#include <vector>
#include <mis/mis.h>
#include <iag_native_runtime/windows_camera_live.h>
#include "plugins/cinematography/shared_view.h"
extern "C" {
__declspec(dllimport) void* mis_private_viewer() noexcept;
__declspec(dllimport) void* mis_private_live(uint64_t*,uint64_t*) noexcept;
__declspec(dllimport) bool mis_private_subject(mis_ref,const char*,bool,uint32_t*) noexcept;
__declspec(dllimport) const wchar_t* mis_private_user() noexcept;
}
static auto& shared_view(){return *static_cast<camera::spatial::native::Viewer*>(mis_private_viewer());}
#include "module.h"
using Driver=helm::module::Driver;
using Decide=decltype(&Driver::decide);
struct Port {
 static void poll(Driver&,Decide);
 static void detach();
 static void observe(mis_ref);
 static void effect(mis_ref,helm::module::Effect);
};
using namespace iag::native_runtime;
using namespace iag::native_runtime::camera_462;
static GameApi* g_game{};
static uint64_t generation{},session_epoch{};
static DWORD owner{};
static Driver* session{};
static Decide decide{};
static uint64_t SessionEpoch(){return session_epoch;}
static bool valid(){
 if(!session||!g_game||owner!=GetCurrentThreadId())return false;
 uint64_t n{},e{};
 return mis_private_live(&n,&e)==g_game&&generation==n&&e==session_epoch;
}
namespace mis_trigger {struct EventScopeHeader {void* v;uint64_t scope_type;unsigned object_id;};}
#define Log(...) ((void)0)
#include <climits>
#include <cstdarg>
#include "heading.h"
#include "pilot.h"
void Port::poll(Driver& d,Decide fn){
 if(!session){
  g_game=static_cast<GameApi*>(mis_private_live(&generation,&session_epoch));
  if(!g_game||!fn)return;
  owner=GetCurrentThreadId();session=&d;decide=fn;hull42::viewer=&shared_view();
 }
 if(session==&d&&valid())pilot24();
}
void Port::detach(){
 using namespace drive24;
 heading::reset();
 panel.update(false);panel={};
 caption11::hide();
 if(win&&prev&&GetWindowLongPtrW(win,GWLP_WNDPROC)==(LONG_PTR)proc){
  SetWindowLongPtrW(win,GWLP_WNDPROC,(LONG_PTR)prev);
  SetWindowTextW(win,oldTitle.c_str());
 }
 if(hull42::viewer){hull42::viewer->discard_drive();hull42::viewer->control={};}
 hull42::start={};hull42::saved={};hull42::viewer=nullptr;hull42::look.reset();win=nullptr;prev=nullptr;
 session=nullptr;g_game=nullptr;decide=nullptr;owner=0;
 lane::reset();leg43::members={};leg43::seat={};leg43::receipt={};
 passage={};guidance={};shown=candidateFleet=selected=~0u;bound={};tracked=scanDue=false;
 handoff={};passF8=false;requestedFleet=~0u;
 ready=hidden=ime=dragging=breakTurn=tail=settle_guard=false;typing=focus=true;denied=0;
}
void Port::observe(mis_ref r){
 unsigned fleet{};
 if(r.kind==64&&valid()&&mis_private_subject(r,helm::module::selection,true,&fleet))
  drive24::candidateFleet=fleet;
}
void Port::effect(mis_ref r,helm::module::Effect i){
 if(unsigned(i)>=std::size(helm::module::effects)||!valid())return;
 mis_trigger::EventScopeHeader x{nullptr,r.kind,0};
 if(!mis_private_subject(r,helm::module::effects[i],false,&x.object_id))return;
 if(i==helm::module::lane_begin){
  lane::listening=leg43::localFleet(x.object_id)&&x.object_id==leg43::seat.fleet;
  return;
 }
 if(x.scope_type==2&&!lane::listening)return;
 if(x.scope_type==64&&!leg43::localFleet(x.object_id))return;
 auto s=&x;
#include "effects.inc"
extern "C" __declspec(dllexport) void mis_plugin(const mis_host* h){helm::module::Module<Port>::start(h);}
