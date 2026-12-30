// SPDX-License-Identifier: MPL-2.0
namespace take43 {
constexpr uintptr_t selection=0x335a3d8,definitions=0x33576e8,activate=0x102afd0;
constexpr unsigned none=~0u;
static bool supported(){
 return valid()&&g_game->profile().build_id&&
  std::string_view(g_game->profile().build_id)=="sha256:acacab222b23eac42b350ce6f0eb951b036cde3c6f282625dee33b2b3e710f38";
}

struct Gui {

 const void* flag{};
 void* (*toggle)(void*){};
 std::optional<bool> read(){
  if(!flag){
   if(!supported())return {};
   flag=reinterpret_cast<const void*>(g_game->Address(0x335a3c9));
   toggle=g_game->FunctionAt<decltype(toggle)>(0xfe6040);
  }
  unsigned char value{};
  if(!MemoryReader{}.Read(flag,0,value))return {};
  return value!=0;
 }
 void flip() const {
  alignas(8) std::byte result[0x38]{};
  toggle(result);
 }
};

static unsigned current(){
 if(!supported())return none;
 MemoryReader m;
 const void *ui{},*row{};
 unsigned count{},kind{},id{},ownerId{};
 if(!g_game->ReadGlobalPointer(m,selection,ui)||!m.Read(ui,0xb1c,count)||count!=1||
    !m.Read(ui,0xb10,row)||!m.Read(row,8,kind)||kind!=1||!m.Read(row,12,id)||id==none)return none;
 auto fleet=g_game->ResolvePdxObject(g_game->profile().move_fleet.fleets,id);
 auto local=g_game->LocalObservedCountry();
 if(!local||!fleet||!m.Read(fleet,0x44c,ownerId)||ownerId==none||
    g_game->CountryId(local)!=ownerId||g_game->FleetControllerRef(fleet)!=ownerId)return none;
 return id;
}
enum class Action { take, leave, slow, resume, first, next, go, scan };
static constexpr std::string_view names[]{
 "mis_helm_button_take","mis_helm_button_leave","mis_helm_button_slow","mis_helm_button_resume",
 "mis_helm_lane_button_first","mis_helm_lane_button_next","mis_helm_lane_button_go","mis_helm_lane_button_scan"
};
static const void* definition(std::string_view key){
 MemoryReader m(true);
 const void *db{},*rows{},*found{};
 unsigned count{};
 if(!g_game->ReadGlobalPointer(m,definitions,db)||!m.Read(db,0x64,count)||
    !count||count>65536||!m.Read(db,0x58,rows))return nullptr;

 for(unsigned i=0;i<count;++i){
  const void* entry{};size_t len{},capacity{};
  if(!m.Read(rows,i*sizeof(entry),entry)||!m.Read(entry,0x30,len))return nullptr;
  if(len!=key.size())continue;
  if(!m.Read(entry,0x38,capacity)||capacity<len)return nullptr;
  const void* text=entry;
  if(capacity>=16&&!m.Read(entry,0x20,text))return nullptr;
  char name[sizeof("mis_helm_lane_button_first")]{};
  if(len>sizeof name)return nullptr;
  for(size_t j=0;j<len;++j)if(!m.Read(text,(capacity>=16?0:0x20)+j,name[j]))return nullptr;
  if(memcmp(name,key.data(),len))continue;
  unsigned char disabled{};
  if(found||!m.Read(entry,0x71,disabled)||disabled)return nullptr;
  found=entry;
 }
 return found;
}

struct Context {
 std::byte reserved[0x308];
 const void* effect;
 std::byte unused[0xd0];
 const void* overrideSelection;
};
static_assert(offsetof(Context,effect)==0x308&&offsetof(Context,overrideSelection)==0x3e0);
static const char* send(Action action,unsigned expected){
 if(expected==none||!supported())return "world";
 auto code=reinterpret_cast<const unsigned char*>(g_game->Address(activate));
 constexpr unsigned char start[]={0x48,0x89,0x5c,0x24,0x18,0x55,0x56,0x57,0x41,0x54,0x41,0x55};
 constexpr unsigned char post[]={0x33,0xd2,0x48,0x8b,0xce,0xe8,0x5a,0x51,0x66,0xff};
 if(!g_game->IsTextPointer(code)||!g_game->IsTextPointer(code+0x780)||
    memcmp(code,start,sizeof start)||memcmp(code+0x5fc,post,sizeof post))return "layout";
 Context context{};
 context.effect=definition(names[unsigned(action)]);
 if(!context.effect)return "definition";

 if(action==Action::leave){
  auto f=g_game->ResolvePdxObject(g_game->profile().move_fleet.fleets,expected);
  auto local=g_game->LocalObservedCountry();
  if(!local||!f||!leg43::localFleet(expected)||g_game->FleetControllerRef(f)!=g_game->CountryId(local))return "country";
 }else if(current()!=expected)return "selection";
 g_game->FunctionAt<void(*)(const Context*)>(activate)(&context);
 return nullptr;
}
static bool post(Action action,helm::Seat seat){
 const auto reason=!seat.same(leg43::seat)||seat.world!=(uintptr_t)g_game->CurrentGameState()?"seat":
  action!=Action::leave&&!seat.same(leg43::resolve(seat.ship))?"ship":send(action,seat.fleet);
 heading::trace("route=native action=%s fleet=%u result=%s",names[unsigned(action)].data(),seat.fleet,reason?reason:"dispatched");
 return !reason;
}
}
