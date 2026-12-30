// SPDX-License-Identifier: MPL-2.0
#define MIS_SPATIAL_API __declspec(dllexport)
#include "plugins/cinematography/spatial_provider.h"
#include <iag_native_runtime/windows_camera_live.h>
using namespace iag::native_runtime::camera_462;
namespace camera::spatial::provider {
namespace {
SavedPlayerCamera saved{};
Subject chosen{};
uint64_t lastlog{};
bool read(LiveCameraOps& ops,uintptr_t& id,CameraSnapshot& s){
 std::string err;
 return ReadCameraSnapshot(ops.reader(),ops.module_base(),ops.idler_vtable_rva(),id,s,err)
  &&s.pending_system_id==kInvalidObjectId;
}
void trace(const char* tag,const CameraSnapshot& s){
 auto a=s.current,b=s.target;
 Log("S42 %s %llu %u %d %u %d %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.5f eye %.5f %.5f %.5f",
 tag,GetTickCount64(),s.current_system_id,s.focus_type,s.focus_id,s.snappoint,
 a.x,a.y,a.z,a.zoom,a.pitch,a.yaw,b.x,b.y,b.z,b.zoom,b.pitch,b.yaw,s.eye_pos.x,s.eye_pos.y,s.eye_pos.z);
}
}
Source& source() noexcept {static Source one;return one;}
bool Source::current() noexcept {
 return valid() && mis::life::current()==generation && !mis::life::retiring() &&
 g_game->LocalObservedCountry() && g_game->CountryId(g_game->LocalObservedCountry())!=kInvalidObjectId;
}

__declspec(dllexport) bool local(uint32_t audience) noexcept {
 if(!source().current())return false;
 auto country=g_game->LocalObservedCountry();
 return country&&g_game->CountryId(country)==audience&&session::local_audience(country);
}
__declspec(dllexport) const char* request(mis_call* call,uint32_t& audience) noexcept try {
 using namespace mis::planet_start;
 uint32_t id{};
 if(!call||!ordinary||site_origin!=O::sync_effect||!capture(call->ref,id))return nullptr;

 MemoryReader reader;
 const void* root{};
 uint64_t kind{};
 if(!reader.Read(subject,48,root)||!reader.Read(root,8,kind)||kind!=4||
    !reader.Read(root,16,audience)||!local(audience)){
  Log("camera: no local country event root");
  return nullptr;
 }

 using Origin=const char* (*)(const char*);
 static auto origin=reinterpret_cast<Origin>(GetProcAddress(GetModuleHandleW(nullptr),
     "?PHYSFS_getRealDir@@YAPEBDPEBD@Z"));
 std::string_view location=call->args.location;
 constexpr std::string_view prefix="file: ";
 const auto start=location.find(prefix);
 const auto end=location.rfind(" line: ");
 if(origin&&start!=location.npos&&end!=location.npos&&end>start+prefix.size()){
  std::string file(location.substr(start+prefix.size(),end-start-prefix.size()));
  std::replace(file.begin(),file.end(),'\\','/');
  if(auto path=origin(file.c_str());path&&*path)return path;
 }
 Log("camera: unresolved script source %s",call->args.location.c_str());
 return nullptr;
}catch(...){return nullptr;}
bool Source::selection(Subject& s) noexcept try{
 LiveCameraOps ops{*g_game};uintptr_t id{};CameraSnapshot snap{};
 if(!read(ops,id,snap))return false;
 if(!saved.captured)chosen={};
 if(snap.has_focus())chosen={uint32_t(snap.focus_type+1),snap.focus_id};
 s=chosen;Log("S42 selected %llu %u %u",GetTickCount64(),s.kind,s.id);return s.kind!=0;
}catch(...){return false;}
bool Source::scope(mis_ref r,Subject& s) noexcept{
 uint32_t id{};if(!mis_private_subject(r,mis::planet_start::word.data(),false,&id))return false;
 unsigned k=r.kind==2?3:r.kind==8?1:r.kind==64?4:0;
 if(!k)return false;s={k,id};return true;
}
bool Source::visible_position(Subject s,Point& p) noexcept try{
 View admitted{};if(!inspect(admitted))return false;
 if(!s.kind||s.kind>kSelectables.size()+1||s.id==kInvalidObjectId)return false;
 LiveCameraOps ops{*g_game};uintptr_t id{};CameraSnapshot snap{};std::string error;
 if(!read(ops,id,snap)||!ops.VerifyBindings(error)){Log("S34 read/bind rejected %s",error.c_str());return false;}
 if(s.kind==kSelectables.size()+1){
  ResolvedSelectable station{};
  if(!ResolveTargetSelectable(ops.reader(),ops.module_base(),CameraTargetKind::kStarbase,s.id,station,error))return false;
  s={uint32_t(station.selectable_type+1),station.resolved_id};
 }
 if(!s.kind||s.kind>kSelectables.size())return false;
 const auto& row=kSelectables[s.kind-1];
 auto obj=ResolveDatabaseObject(ops.reader(),ops.module_base(),row.database_rva,row.null_rva,row.id_offset,s.id);
 if(!obj){Log("S34 missing");return false;}
 auto ptr=obj+row.selectable_offset;
 if(!ops.Visible(row.selectable_type,obj,ptr)){Log("S34 invisible");return false;} if(ops.SystemOf(ptr)!=snap.current_system_id){Log("S34 outside %u vs %u",ops.SystemOf(ptr),snap.current_system_id);return false;}
 auto a=ops.Position(ptr);p={a.x,a.y,a.z};
 if(GetTickCount64()>=lastlog)Log("S42 sample %llu %u %u %u %.5f %.5f %.5f",GetTickCount64(),s.kind,s.id,snap.current_system_id,p.x,p.y,p.z);
 return true;
}catch(...){return false;}
bool available(LiveCameraOps& ops,uintptr_t id){
 auto cam=id+kIdlerCameraOffset;
 return !ops.CameraLocked(cam)&&!ops.InputActive(cam);
}
bool Source::begin(Pose& p) noexcept try{
 if(saved.captured)return false;
 LiveCameraOps ops{*g_game};uintptr_t id{};CameraSnapshot s{};std::string error;
 if(!ops.VerifyBindings(error)||!read(ops,id,s)||!available(ops,id))return false;
 auto a=s.current;p={{a.x,a.y,a.z},a.zoom,a.pitch,-a.yaw};
 saved.scope="movie";saved.idler_address=id;saved.snapshot=saved.last=s;saved.world_generation=generation;
 saved.country_id=g_game->CountryId(g_game->LocalObservedCountry());saved.captured=true;
 trace("before",s);return true;
}catch(...){return false;}
bool same(LiveCameraOps& ops,uintptr_t& id,CameraSnapshot& s){
 return saved.captured&&saved.world_generation==generation&&saved.country_id==g_game->CountryId(g_game->LocalObservedCountry())&&
 read(ops,id,s)&&id==saved.idler_address&&saved.snapshot.current_system_id==s.current_system_id&&available(ops,id);
}
bool Source::write(const Pose& p) noexcept try{
 LiveCameraOps ops{*g_game};uintptr_t id{};CameraSnapshot s{};
 if(!same(ops,id,s)){forget();return false;}
 auto cam=id+kIdlerCameraOffset;
 if(s.has_focus()){chosen={uint32_t(s.focus_type+1),s.focus_id};ops.AbortObjectFocus(cam);}
 auto a=s.current;a.x=p.centre.x;a.y=p.centre.y;a.z=p.centre.z;a.zoom=p.distance;a.pitch=p.pitch;a.yaw=-p.yaw;
 ops.WriteCameraPose(cam,a,a,std::nullopt,std::nullopt);
 ops.UpdateInternalCamera(cam);ops.UpdateClipPlanes(cam);
 if(!read(ops,id,saved.last))return false;
 auto now=GetTickCount64();
 if(now>=lastlog){trace("pose",saved.last);lastlog=now+32;}
 return true;
}catch(...){return false;}
void Source::forget() noexcept{saved={};chosen={};lastlog=0;}
void Source::finish() noexcept try{
 LiveCameraOps ops{*g_game};uintptr_t id{};CameraSnapshot s{};
 if(same(ops,id,s)){trace("previous",saved.last);trace("return",s);

 if(s.snappoint==saved.last.snappoint && s.focus_type==saved.last.focus_type &&
    s.focus_id==saved.last.focus_id && s.target.y==saved.last.target.y && !s.has_focus()&&!saved.last.has_focus()&&
    std::abs(s.target.x-saved.last.target.x)<.01f&&std::abs(s.target.z-saved.last.target.z)<.01f&&
    std::abs(std::remainder(s.target.yaw-saved.last.target.yaw,6.2831853f))<.001f)
    saved.last.target.pitch=s.target.pitch;
 CameraObserverRequest r{};r.kind=CameraTargetKind::kRestore;r.scope="movie";
 auto result=ApplyObserverCamera(ops,saved,r);
 Log("S42 restore %d %s",int(result.ok),result.detail.c_str());
 if(result.ok)trace("after",result.after);
 }
 forget();
}catch(...){forget();}
}

namespace camera::spatial::provider {
bool Source::inspect(View& v) noexcept try {
 if(!current())return false;
 LiveCameraOps ops{*g_game}; uintptr_t id{};CameraSnapshot s{};std::string err;
 if(!ops.VerifyBindings(err)||!read(ops,id,s)||s.current_system_id==kInvalidObjectId)return false;
 auto& row=kSelectables[kSelectableGalacticObject];
 auto sys=ResolveDatabaseObject(ops.reader(),ops.module_base(),row.database_rva,row.null_rva,row.id_offset,s.current_system_id);
 if(!sys||!ops.CanEnterSystem(id+kIdlerCameraOffset,sys))return false;
 auto a=s.current;
 v={generation,s.current_system_id,g_game->CountryId(g_game->LocalObservedCountry()),
    {{a.x,a.y,a.z},a.zoom,a.pitch,-a.yaw},{s.eye_pos.x,s.eye_pos.y,s.eye_pos.z}};
 return true;
}catch(...){return false;}
bool Source::enumerate(void* ctx,Visit add) noexcept try {
 View v{};if(!inspect(v))return false;
 LiveCameraOps ops{*g_game};auto& r=ops.reader();
 for(const auto& row:kSelectables){
  const auto type=row.selectable_type;

  if(type==kSelectableGalacticObject)continue;
  std::string kind(row.class_name.substr(1));
  for(auto& c:kind)c=static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  unsigned found=0;
  uintptr_t db{},slots{},nil{};uint32_t n{};
  if(!r.Read(ops.module_base()+row.database_rva,db)||!db||!r.Read(ops.module_base()+row.null_rva,nil)||
     !r.Read(db+0x20,n)||!r.Read(db+0x18,slots)||!slots)continue;
  for(size_t i=0;i<n;++i){
   uintptr_t obj{};uint32_t key{};
   if(!r.Read(slots+i*16+8,obj)||!obj||obj==nil||!r.Read(obj+row.id_offset,key)||(key&0xffffff)!=i||key==kInvalidObjectId)continue;
   auto ptr=obj+row.selectable_offset;
   if(ops.SystemOf(ptr)!=v.system||!ops.Visible(type,obj,ptr))continue;
   auto a=ops.Position(ptr);
   add(ctx,{uint32_t(type+1),key},kind.c_str(),{a.x,a.y,a.z});
   ++found;
  }
  Log("catalog %u %s %u",v.system,kind.c_str(),found);
 }
 return true;
}catch(...){return false;}
}

#include "movie_hull.inc"
namespace camera::spatial::provider {
bool Source::heading(Subject s,Subject& body,float& angle) noexcept {
 return (s.kind==1||s.kind==4) && orientation::camera_heading(s,body,angle);
}
}
