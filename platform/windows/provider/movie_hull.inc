// SPDX-License-Identifier: MPL-2.0
namespace orientation {
using namespace camera;

uintptr_t fleet(LiveCameraOps& ops,uint32_t fid,uint32_t& member){
 auto& r=ops.reader();
 auto& row=kSelectables[kSelectableFleet];
 auto f=ResolveDatabaseObject(r,ops.module_base(),row.database_rva,row.null_rva,row.id_offset,fid);
 uintptr_t data{};int n{};
 if(!f||    !r.Read(f+0x32c,n)||n!=1||!r.Read(f+0x320,data)||!data||!r.Read(data,member))return 0;
 return f;
}
struct View {
 LiveCameraOps& ops;
 uint32_t fleetid;
 CameraSnapshot snap;
 ResolvedSelectable hull{};
 bool visible(uint32_t ship){
  std::string err;uint32_t fid{},member{};
  return ResolveTargetSelectable(ops.reader(),ops.module_base(),CameraTargetKind::kShip,ship,hull,err)&&
   ops.reader().Read(hull.selectable_ptr+kShipSpatialFleetOffset,fid)&&fid==fleetid&&
   ops.Visible(kSelectableShip,hull.object_ptr,hull.selectable_ptr)&&ops.SystemOf(hull.selectable_ptr)==snap.current_system_id;
 }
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
};

bool camera_heading(spatial::Subject key,spatial::Subject& member,float& yaw) noexcept try{
 using namespace spatial::provider;
 if(!source().current())return false;
 LiveCameraOps ops{*g_game};uintptr_t id{};CameraSnapshot s{};
 uint32_t shipid{},fleetid{};float x{},z{};std::string err;
 if(!ops.VerifyBindings(err)||!(saved.captured?same(ops,id,s):read(ops,id,s)&&available(ops,id)))return false;
 if(key.kind==4){
  fleetid=key.id;
  if(!fleet(ops,fleetid,shipid))return false;
 }else if(key.kind==1){
  shipid=key.id;
  ResolvedSelectable h{};std::string e;
  if(!ResolveTargetSelectable(ops.reader(),ops.module_base(),CameraTargetKind::kShip,shipid,h,e)||
    !ops.reader().Read(h.selectable_ptr+kShipSpatialFleetOffset,fleetid))return false;
 }else return false;
 orientation::View v{ops,fleetid,s};
 if(!v.visible(shipid)||!v.bow(shipid,x,z))return false;
 member={1,shipid};
 yaw=std::atan2(x,z);
 if(GetTickCount64()>=lastlog)Log("heading %llu %u %.8f",GetTickCount64(),shipid,yaw);
 return true;
}catch(...){return false;}
}
