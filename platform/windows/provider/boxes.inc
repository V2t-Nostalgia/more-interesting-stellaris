// SPDX-License-Identifier: MPL-2.0
bool prepare_boxes() noexcept {
 auto image=GetModuleHandleW(nullptr);
 if(!image||!api.resolve(image))return false;
 base=reinterpret_cast<uintptr_t>(image);tid=GetCurrentThreadId();
 return true;
}
bool local_text(mis_ref scope) noexcept {
 if(scope.kind!=4 || scope.id==UINT32_MAX || GetCurrentThreadId()!=tid || !life::current() || !session::active())return false;
 auto game=at(reinterpret_cast<Ptr>(base),0x3359b98);
 if(!game || !catalog::current_movie(game,life::current()))return false;
 auto player=reinterpret_cast<Ptr(*)(Ptr)>(base+0x3037c0)(game);
 return session::local_audience(player) && at<uint32_t>(player,0x20)==scope.id;
}
struct PageInputs {
 std::vector<catalog::Controls> controls;
 std::vector<catalog::Service> auxiliaries;
 std::vector<size_t> requesters;
};
std::string path_text(const std::filesystem::path& path){
 auto u=path.u8string();
 return {reinterpret_cast<const char*>(u.data()),u.size()};
}
std::string declarations(const catalog::Controls& work){
 using V=std::string_view;
 auto trim=[](V v){
  constexpr V spaces=" \t\r\v\f";
  auto first=v.find_first_not_of(spaces);
  return first==V::npos?V{}:v.substr(first,v.find_last_not_of(spaces)-first+1);
 };
 V rest=work.bytes;
 if(rest.starts_with("\xef\xbb\xbf"))rest.remove_prefix(3);
 std::map<V,bool> seen;
 std::string result;
 for(size_t line=1;!rest.empty();++line){
  auto end=rest.find('\n');
  auto row=trim(rest.substr(0,end));
  rest.remove_prefix(end==V::npos?rest.size():end+1);
  if(row.empty()||row.front()=='#')continue;
  auto eq=row.find('=');
  auto name=trim(row.substr(0,eq)),channel=eq==V::npos?V{}:trim(row.substr(eq+1));
  if(name.empty()||name.find('\0')!=V::npos||channel.empty()||
     channel.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789_.-")!=V::npos||
     !seen.emplace(name,true).second){
   diagnostic((path_text(work.root)+"/"+work.resource+" line "+std::to_string(line)+
               ": invalid name, channel or duplicate control, skipping line").c_str());
   continue;
  }
  result.append(name).append("=").append(channel).append("\n");
 }
 return result;
}
bool bind_boxes(HMODULE module,life::Entry entry,PageInputs& page) noexcept {
 if(!module||names||value||GetProcAddress(module,"mis_plugin")!=reinterpret_cast<FARPROC>(entry))return false;
 using SupplyControls=bool(*)(size_t,const void*,size_t,bool(*)(mis_ref) noexcept) noexcept;
 auto load=named<SupplyControls>(module,"control_load");
 auto query=named<Query>(module,"control_name");
 auto read=named<Query>(module,"control_value");
 if(!query||!read||!load)return false;
 for(size_t i=0;i<page.controls.size();++i){
  auto& work=page.controls[i];
  try{
   auto rows=declarations(work);
   work.loaded=!rows.empty() && load(i,rows.data(),rows.size(),local_text);
   if(!work.loaded)diagnostic((path_text(work.root)+"/"+work.resource+": no controls accepted by provider").c_str());
  }catch(...){work.loaded=false;diagnostic("Cannot prepare control declarations for provider");}
 }
 if(std::none_of(page.controls.begin(),page.controls.end(),[](auto& w){return w.loaded;}))return false;
 if(std::none_of(page.requesters.begin(),page.requesters.end(),
                 [&](size_t i){return page.controls[i].loaded;}))page.auxiliaries.clear();
 names=query;value=read;
 catalog::controls.swap(page.controls);
 catalog::auxiliaries.swap(page.auxiliaries);
 return true;
}
bool read_controls(catalog::Controls& work) noexcept try {
 using namespace session_input;
 auto path=work.root;
 for(auto& part:fs::u8path(work.resource)){
  if(!regular(path,true))return false;
  path/=part;
 }
 if(!regular(path))return false;
 std::ifstream stream(path,std::ios::binary);
 if(!stream)return false;
 work.bytes.assign(std::istreambuf_iterator<char>(stream),{});
 return !stream.bad() && work.bytes.size()==fs::file_size(path);
}catch(...){return false;}

// Read only direct container names, skipping comments, quoted text and child controls.
std::string gui_token(std::istream& input){
 std::string word;
 for(;;){
  input>>std::ws;
  if(input.peek()!='#')break;
  std::getline(input,word);
 }
 word.clear();
 int c=input.get();
 if(c==EOF)return {};
 if(c=='"'){
  while((c=input.get())!=EOF && c!='"'){
   if(c=='\\')c=input.get();
   word+=char(c);
  }
  // Quoted punctuation is data and cannot change nesting.
  return word.empty() || word=="{" || word=="}" || word=="=" ? "\"\"" : word;
 }
 word+=char(c);
 if(c=='{'||c=='}'||c=='=')return word;
 while((c=input.peek())!=EOF && !std::isspace((unsigned char)c) && !std::strchr("{}=#\"",c))
  word+=char(input.get());
 return word;
}
void panels(std::istream& file,size_t work,decltype(panelOwners)& pending){
 int depth=0,container=0;
 std::string prev,field;
 for(;;){
  auto t=gui_token(file);
  if(t.empty())break;
  if(t=="{"){
   ++depth;
   if(depth==2 && prev=="=" && _stricmp(field.c_str(),"containerWindowType")==0)container=depth;
  }else if(t=="}"){
   if(container==depth)container=0;
   --depth;
  }else if(container && depth==container && prev=="=" && _stricmp(field.c_str(),"name")==0){
   pending.emplace(t,work);
  }
  field=std::move(prev);prev=std::move(t);
 }
}
bool verify_boxes() noexcept {
 panelOwners.clear();
 for(size_t i=0;i<catalog::controls.size();++i){
  auto& work=catalog::controls[i];
  work.verified=false;
  if(!work.loaded)continue;
  try{
   catalog::Controls check{work.root,work.resource};
   if(!read_controls(check)||check.bytes!=work.bytes){diagnostic("changed controls skipped");continue;}
   namespace fs=std::filesystem;
   auto dir=work.root/"interface";
   if(!session_input::regular(dir,true))continue;
   decltype(panelOwners) pending;
   for(auto& entry:fs::directory_iterator(dir)){
    auto path=entry.path();
    if(_wcsicmp(path.extension().c_str(),L".gui")||!session_input::regular(path))continue;
    auto key=path.lexically_relative(work.root).generic_u8string();
    auto k=reinterpret_cast<const char*>(key.c_str());
    auto origin=api.origin(k);
    if(!origin||api.link(k)||!fs::equivalent(work.root,fs::u8path(origin)))continue;
    std::ifstream gui(path,std::ios::binary);
    if(!gui)throw std::ios_base::failure("cannot open GUI");
    panels(gui,i,pending);
    if(gui.bad())throw std::ios_base::failure("cannot read GUI");
   }
   // Transfer complete nodes. Only cross-work collisions remain in pending.
   panelOwners.merge(pending);
   for(auto& item:pending)panelOwners.at(item.first)=SIZE_MAX;
   work.verified=true;
  }catch(...){diagnostic("unavailable control source skipped");}
 }
 return true;
}
bool service_file(const std::string& name){
 if(name.find_first_of("/\\:")!=name.npos||name.find('\0')!=name.npos)return false;
 auto leaf=std::filesystem::u8path(name);
 if(_wcsicmp(leaf.extension().c_str(),L".dll"))return false;
 auto stem=leaf.native().substr(0,leaf.native().find(L'.'));
 stem.resize(stem.find_last_not_of(L' ')+1);
 for(auto& c:stem)if(c>=L'a'&&c<=L'z')c-=32;
 if(stem==L"CON"||stem==L"PRN"||stem==L"AUX"||stem==L"NUL"||stem==L"CONIN$"||stem==L"CONOUT$")return false;
 return !(stem.size()==4&&(stem.starts_with(L"COM")||stem.starts_with(L"LPT"))&&
          wcschr(L"0123456789¹²³",stem.back()));
}
bool page_inputs(const Inputs& in,const Package& p,PageInputs& page){
 namespace fs=std::filesystem;
 using namespace session_input;
 const auto& roots=in.requests.at(p.capability);
 if(p.declarations.empty()||!owned_export(p.image,"control_load"))return false;
 std::string resource;
 if(!resource_name(p.image,"control_resource",resource))return false;
 for(auto& root:roots){
  catalog::Controls work{root,resource};
  if(read_controls(work))page.controls.push_back(std::move(work));
  else diagnostic((path_text(root)+"/"+resource+": missing or unreadable controls, skipping work").c_str());
 }
 if(page.controls.empty())return false;
 try{
  auto dir=in.installation/"services",index=dir/"plugins.json";
  if(!fs::exists(index))return true;
  if(!regular(dir,true)||!regular(index)){
   diagnostic("services/plugins.json: unsafe directory or index file, skipping local service");
   return true;
  }
  std::ifstream cfg(index,std::ios::binary);
  auto data=nlohmann::json::parse(cfg);
  if(!data.is_object()){
   diagnostic("services/plugins.json: expected an object, skipping local service");
   return true;
  }
  if(!data.contains(p.capability))return true;
  auto& service=data.at(p.capability);
  auto r=in.requests.find(service.at("capability").get<std::string>());
  if(r==in.requests.end())return true;
  for(size_t i=0;i<page.controls.size();++i)
   if(std::find(r->second.begin(),r->second.end(),page.controls[i].root)!=r->second.end())
    page.requesters.push_back(i);
  if(page.requesters.empty())return true;
  auto name=service.at("file").get<std::string>();
  if(!service_file(name)||!regular(dir/fs::u8path(name))){
   diagnostic(("services/plugins.json: unsafe or missing service DLL for "+p.capability).c_str());
   return true;
  }
  auto file=dir/fs::u8path(name);
  std::string hash;
  if(service.contains("sha")){
   if(service["sha"].is_string())hash=service["sha"].get<std::string>();
   bool match=false;
   try{match=hash.size()==64 && pinned(file,hash.c_str());}catch(...){}
   if(!match)diagnostic((path_text(file)+": SHA mismatch with services/plugins.json, file may be damaged or replaced, continuing").c_str());
  }
  page.auxiliaries.push_back({std::move(file),std::move(hash)});
 }catch(const nlohmann::json::exception& e){
  diagnostic(("services/plugins.json: invalid index or entry for "+p.capability+": "+e.what()).c_str());
 }catch(...){diagnostic("services/plugins.json: cannot read service configuration, skipping service");}
 return true;
}
