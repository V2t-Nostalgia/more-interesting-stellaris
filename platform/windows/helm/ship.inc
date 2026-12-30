// SPDX-License-Identifier: MPL-2.0
namespace hull42 {
using namespace camera_462;
static ::camera::spatial::native::Viewer* viewer{};
static SavedPlayerCamera saved{},start{};
::camera::Look look;
struct View {
 LiveCameraOps& ops;
 uintptr_t id;
 CameraSnapshot snap;
 bool valid;

 static inline const void* world{};
 static inline uint64_t epoch{};
 static inline uintptr_t idler{};
 static inline ULONGLONG next{};
 ResolvedSelectable hull{};
 bool current(uint64_t gen) const {
  return gen==generation && world && g_game->CurrentGameState()==world && epoch==SessionEpoch() &&
   id==idler && ::valid() &&
   g_game->LocalObservedCountry() && g_game->CountryId(g_game->LocalObservedCountry())!=~0u;
 }
 bool owned_visible(uint32_t ship){
  std::string err;
  if(!valid||!ResolveTargetSelectable(ops.reader(),ops.module_base(),CameraTargetKind::kShip,ship,hull,err))return false;
  auto& row=kSelectables[kSelectableFleet];
  uint32_t fid=~0u,owner=~0u;
  if(!ops.reader().Read(hull.selectable_ptr+kShipSpatialFleetOffset,fid)||fid!=leg43::seat.fleet)return false;
  auto f=ResolveDatabaseObject(ops.reader(),ops.module_base(),row.database_rva,row.null_rva,row.id_offset,fid);
  return f&&ops.reader().Read(f+0x44c,owner)&&owner==g_game->CountryId(g_game->LocalObservedCountry())&&ops.Visible(kSelectableShip,hull.object_ptr,hull.selectable_ptr)
         &&ops.SystemOf(hull.selectable_ptr)==leg43::seat.system;
 }
 void trace(const char* tag,const CameraSnapshot& z){
  auto a=z.current,b=z.target;
  Log("C42 %s %llu %u %d %u %d %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.5f %.5f\n",
  tag,GetTickCount64(),z.current_system_id,z.focus_type,z.focus_id,z.snappoint,
  a.x,a.y,a.z,a.zoom,a.pitch,a.yaw,b.x,b.y,b.z,b.zoom,b.pitch,b.yaw);
 }
 bool begin_ship(uint32_t ship,float dist){
  return viewer->begin_drive([&](auto&){saved=std::exchange(start,SavedPlayerCamera{});return capture(ship,dist,saved);});
 }
 bool capture(uint32_t ship,float dist,SavedPlayerCamera& saved){
  CameraObserverRequest r{};r.kind=CameraTargetKind::kShip;r.target_id=ship;r.focus_follow=false;r.scope="follow42";
  auto res=ApplyObserverCamera(ops,saved,r);
  Log("C42 begin %llu %d %s\n",GetTickCount64(),int(res.ok),res.detail.c_str());
  trace("before",res.before);
  if(!res.ok){if(saved.captured)restore(saved);return false;}
  auto p=res.after.current;p.zoom=dist;p.pitch=.82f;
  auto c=id+kIdlerCameraOffset;
  ops.WriteCameraPose(c,p,p,std::nullopt,std::nullopt);
  ops.UpdateInternalCamera(c);ops.UpdateClipPlanes(c);
  snap=res.after;
  p.yaw=.5f;
  ops.WriteCameraPose(c,p,p,std::nullopt,std::nullopt);ops.UpdateInternalCamera(c);
  Vec3f eye{};
  if(!ops.reader().Read(c+kCCameraPositionOffset,eye)){restore(saved);return false;}
  sign=eye.x<p.x?-1.f:1.f;
  next=0;
  return true;
 }
 bool following(uint32_t ship){
  return viewer->drive([&](auto&){
  if(snap.focus_type!=saved.last.focus_type||snap.focus_id!=saved.last.focus_id||ship!=leg43::seat.ship||snap.current_system_id!=leg43::seat.system)return false;
  return true;});
 }
 static inline float sign;
 float angle{},bx{},bz{};
 bool bow(uint32_t ship,float& x,float& z){
  auto& r=ops.reader();
  uintptr_t root{},scene{},list{},data{};
  int ix{},n{};uint32_t ref{};
  if(!r.Read(hull.selectable_ptr+0xfcc,ix)||ix<0||
     !r.Read(ops.module_base()+0x335a3d8,root)||!root||
     !r.Read(root+0x198,scene)||!scene||!r.Read(scene+0x78,list)||!list||
     !r.Read(list+0x14,n)||ix>=n||!r.Read(list+8,data)||!data)return false;
  auto item=data+0x2e0ull*ix;
  Vec3f pos{};
  if(!r.Read(item+0x1c,ref)||ref!=ship||!r.Read(item+0x110,angle)||
     !r.Read(item+0x118,pos)||!std::isfinite(angle))return false;
  auto p=ops.Position(hull.selectable_ptr);
  if(pos.x!=p.x||pos.y!=p.y||pos.z!=p.z)return false;
  x=bx=-std::sin(angle);z=bz=std::cos(angle);
  return true;
 }
 bool orient(float yaw,float pitch,float distance){
  if(!viewer->riding())return false;
  auto ms=GetTickCount64();
  yaw=viewer->ease(yaw,ms);
  float base=yaw;
  look.apply(yaw,pitch,distance,ms);
  auto cam=id+kIdlerCameraOffset;
  auto pose=snap.current;pose.zoom=distance;pose.pitch=pitch;pose.yaw=sign*yaw;
  auto center=ops.Position(hull.selectable_ptr);
  pose.x=center.x;pose.y=center.y+10.f;pose.z=center.z;
  ops.WriteCameraPose(cam,pose,pose,std::nullopt,std::nullopt);
  ops.UpdateInternalCamera(cam);ops.UpdateClipPlanes(cam);
  return true;
 }
 void discard(){viewer->discard_drive();Log("C42 discard\n");}
 void finish(){viewer->finish_drive([&](auto&){return restore(saved);});}
 bool restore(SavedPlayerCamera& saved){
  if(!saved.captured)return false;
  std::string err;uintptr_t now=0;
  if(!ReadCameraSnapshot(ops.reader(),ops.module_base(),ops.idler_vtable_rva(),now,saved.last,err)||now!=id){return false;}
  trace("end",saved.last);
  CameraObserverRequest r{};r.scope="follow42";r.kind=CameraTargetKind::kRestore;
  auto res=ApplyObserverCamera(ops,saved,r);
  trace("after",res.after);
  Log("C42 restore %d %s\n",int(res.ok),res.detail.c_str());return res.ok;
 }
};

void ride(LiveCameraOps& ops,uintptr_t id,const CameraSnapshot& snap,bool ok,bool active){
 View v{ops,id,snap,ok};
 if(!active||!viewer->riding())look.reset();
 if(active&&!viewer->riding()){
  View::world=g_game->CurrentGameState();View::epoch=SessionEpoch();View::idler=id;
 }
 viewer->update(v,{generation,leg43::seat.ship},87.f,.30f);
}
}
