// SPDX-License-Identifier: MPL-2.0
namespace mis::film462 {
extern HMODULE page_module;
extern PageInputs page;
bool owned_export(HMODULE,const char*);
}
namespace catalog {
static void service_error(const Service& s,const char* step,const char* reason,DWORD code=0) noexcept try {
 auto message="local service "+s.image.filename().string()+" "+step+" failed: "+reason;
 if(code)message+=" (Windows error "+std::to_string(code)+")";
 mis::diagnostic(message.c_str());
}catch(...){}
static void stop_service(Service& s) noexcept {
 try{s.stop();}catch(...){service_error(s,"end_local","exception");}
}
void leave_services() noexcept {
 if(!controls.empty())mis::film462::release_boxes();
 for(auto i=auxiliaries.rbegin();i!=auxiliaries.rend();++i){
  if(i->state==Service::Running)stop_service(*i);
  i->state=Service::Offline;
 }
}
static bool load_service(Service& s) noexcept try {
 if(s.start)return true;
 auto h=LoadLibraryExW(s.image.c_str(),nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);
 if(!h){service_error(s,"LoadLibraryExW","cannot load DLL",GetLastError());return false;}
 std::unique_ptr<std::remove_pointer_t<HMODULE>,decltype(&FreeLibrary)> ref(h,FreeLibrary);
 std::wstring path(MAX_PATH,L'\0');
 for(;;){
  auto n=GetModuleFileNameW(h,path.data(),DWORD(path.size()));
  if(!n){service_error(s,"GetModuleFileNameW","cannot read loaded path",GetLastError());return false;}
  if(n<path.size()){path.resize(n);break;}
  path.resize(path.size()*2);
 }
 if(s.image!=path){service_error(s,"path verification","loaded path differs from requested path");return false;}
 auto get=[&](const char* name)->FARPROC{
  auto fn=GetProcAddress(h,name);HMODULE owner{};
  if(!fn){service_error(s,name,"missing export",GetLastError());return nullptr;}
  if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
   reinterpret_cast<LPCWSTR>(fn),&owner)||owner!=h){
   service_error(s,name,"export does not resolve to this DLL");return nullptr;
  }
  return fn;
 };
 auto start=reinterpret_cast<Service::Start>(get("begin_local"));
 if(!start)return false;
 auto stop=reinterpret_cast<Service::Stop>(get("end_local"));
 if(!stop)return false;
 s.start=start;s.stop=stop;
 ref.release(); // Verified exports stay cached for the process lifetime.
 return true;
}catch(...){service_error(s,"DLL loading or verification","exception");return false;}
static void start_service(Service& s,uint32_t country) noexcept {
 s.audience=country;
 if(!load_service(s))return;
 const bool entering=s.state==Service::Offline;
 const char* step=entering?"begin_local":"begin_local audience update";
 try{
  if(s.start(s.image.parent_path().parent_path().c_str(),user.c_str(),country)){
   s.state=Service::Running;
   return;
  }
  service_error(s,step,"returned false");
 }catch(...){service_error(s,step,"exception");}
 stop_service(s);
 s.state=Service::Offline;
}
void refresh_services(uint32_t country) noexcept {
 for(auto& s:auxiliaries)
  if(s.audience!=country)
   start_service(s,country);
}
// page_inputs admits the control provider's indexed service and retains
// the requesting root indices in page even after bind_boxes swaps the vectors.
static void request_local(size_t work,uint64_t worldId) noexcept {
 auto country=current_audience(worldId);
 if(country==UINT32_MAX||work>=controls.size()||!controls[work].verified||auxiliaries.empty())return;
 const auto& roots=mis::film462::page.requesters;
 if(std::find(roots.begin(),roots.end(),work)==roots.end())return;
 auto& service=auxiliaries.front(); // the entry for this provider in services/plugins.json
 if(service.state==Service::Offline){
  mis::diagnostic("local service retry on text request");
  start_service(service,country);
 }
}
void enter_services(uint32_t country,uint64_t worldId) noexcept {
 if(!controls.empty()&&mis::film462::verify_boxes())mis::diagnostic("mounted controls verified");
 if(!auxiliaries.empty()){
  auto module=mis::film462::page_module;
  using Bind=void(*)(uint64_t,decltype(&request_local)) noexcept;
  if(module&&mis::film462::owned_export(module,"control_service"))
   reinterpret_cast<Bind>(GetProcAddress(module,"control_service"))(worldId,request_local);
 }
 for(auto& s:auxiliaries){
  start_service(s,country);
  if(s.state==Service::Running)mis::diagnostic("local service entered");
 }
}
}
