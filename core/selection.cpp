// SPDX-License-Identifier: MPL-2.0
#include <windows.h>
#include <shlobj.h>
#include <list>
#include <sstream>
#include <map>
#include "sources.h"
#include "word_file.h"
#include "services.h"
#include "anchor.inc"
namespace mis {
namespace {
namespace fs=std::filesystem;
Inputs input;
auto& user=input.user;
using Json=nlohmann::json;
using session_input::utf8;
using session_input::module_path;
void report(const fs::path& file,const std::string& reason){
 diagnostic((utf8(file)+": "+reason).c_str());
}
fs::path dll_name(const std::string& name){
 auto file=fs::u8path(name);
 if(name.find_first_of("/\\:")!=name.npos||name.find('\0')!=name.npos||file.has_parent_path())
  throw std::runtime_error("expected a single DLL filename: "+name);
 if(_wcsicmp(file.extension().c_str(),L".dll"))
  throw std::runtime_error("expected .dll extension: "+name);
 return file;
}
std::string check_file(const fs::path& path,const Json& row,const char* field){
 if(!session_input::regular(path))throw std::runtime_error(utf8(path)+" missing or not a regular file");
 if(!row.contains(field))return {};
 auto& value=row.at(field);
 auto expected=value.is_string()?value.get<std::string>():std::string{};
 try{
  auto actual=session_input::sha256(path);
  if(expected.size()!=actual.size()||_stricmp(expected.c_str(),actual.c_str()))
   report(path,"SHA-256 differs from plugins.json; file may be damaged or replaced; continuing");
 }catch(const std::exception& e){report(path,std::string(e.what())+"; continuing");}
 return expected;
}
HMODULE load_entry(const fs::path& path,const char* name,FARPROC& entry){
 auto h=LoadLibraryExW(path.c_str(),nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);
 if(!h)throw std::system_error(GetLastError(),std::system_category(),"LoadLibraryExW");
 try{
  if(!fs::equivalent(path,module_path(h)))throw std::runtime_error("loaded image differs from requested file");
  entry=GetProcAddress(h,name);
  if(!entry)throw std::runtime_error(std::string("missing export ")+name);
  HMODULE owner{};
  if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
     reinterpret_cast<LPCWSTR>(entry),&owner)||owner!=h)
   throw std::runtime_error(std::string("wrong module for export ")+name);
  return h;
 }catch(...){FreeLibrary(h);throw;}
}
void supply(const fs::path& dir,const Json& platform){
 auto path=dir/dll_name(platform.at("file").get<std::string>());
 check_file(path,platform,"sha");
 FARPROC fn{};
 try{
  auto h=load_entry(path,"mis_supply",fn);
  anchor::loaded(h);
  if(!reinterpret_cast<Supply>(fn)(engine,sources)||!sources)
   throw std::runtime_error("mis_supply failed or returned incomplete sources");
 }catch(const std::exception& e){throw std::runtime_error(utf8(path)+": "+e.what());}
}
fs::path user_directory(){
 int count{};auto argv=CommandLineToArgvW(GetCommandLineW(),&count);
 if(!argv)throw std::system_error(GetLastError(),std::system_category(),"CommandLineToArgvW");
 struct Drop {LPWSTR* p;~Drop(){LocalFree(p);}} drop{argv};
 for(int i=count-1;i>0;--i){
  if(_wcsnicmp(argv[i],L"-userdir=",9))continue;
  fs::path d=argv[i]+9;
  if(d.empty())throw std::runtime_error("empty -userdir value");
  return fs::absolute(d).lexically_normal();
 }
 PWSTR docs{};
 auto hr=SHGetKnownFolderPath(FOLDERID_Documents,KF_FLAG_DONT_VERIFY,nullptr,&docs);
 if(FAILED(hr))throw std::runtime_error("cannot locate Documents, HRESULT "+std::to_string(hr));
 fs::path folder(docs);CoTaskMemFree(docs);
 return folder/L"Paradox Interactive"/L"Stellaris";
}
std::ifstream reader(const fs::path& file){
 std::ifstream f(file,std::ios::binary);
 if(!f)throw std::system_error(errno,std::generic_category(),"open");
 f.exceptions(std::ios::badbit);
 return f;
}
Json read_json(const fs::path& file,const char* array){
 auto f=reader(file);
 auto data=Json::parse(f);
 if(!data.at(array).is_array())throw std::runtime_error(std::string(array)+" must be an array");
 return data;
}
fs::path unpacked(const fs::path& file){
 if(_wcsicmp(file.extension().c_str(),L".mod"))throw std::runtime_error("expected .mod extension");
 auto f=reader(file);
 std::string line;fs::path root;
 bool archive=false;
 while(std::getline(f,line)){
  if(line.starts_with("\xef\xbb\xbf"))line.erase(0,3);
  auto first=line.find_first_not_of(" \t");
  if(first==line.npos)continue;
  auto key=line.substr(first,line.find_first_of(" \t=",first)-first);
  if(key!="path"&&key!="archive")continue;
  auto eq=line.find_first_not_of(" \t",first+key.size());
  if(eq==line.npos||line[eq]!='=')continue;
  if(key=="archive"){archive=true;continue;}
  auto a=line.find_first_not_of(" \t",eq+1);
  if(!root.empty())throw std::runtime_error("duplicate path");
  if(a==line.npos||line[a]!='"')throw std::runtime_error("expected quoted path");
  auto b=line.find('"',a+1);
  if(b==line.npos||b==a+1||line.find('\0')!=line.npos)throw std::runtime_error("invalid path");
  auto tail=line.find_first_not_of(" \t\r",b+1);
  if(tail!=line.npos&&line[tail]!='#')throw std::runtime_error("unexpected text after path");
  auto path=fs::u8path(line.substr(a+1,b-a-1));
  if(path.is_relative())path=user/path;
  root=path.lexically_normal();
  if(!root.has_filename())root=root.parent_path();
 }
 if(!f.eof())throw std::runtime_error("incomplete descriptor read");
 if(root.empty())throw std::runtime_error(archive?"archive-only mod unsupported; skipped":"missing path");
 if(!root.is_absolute()||!fs::is_directory(root))throw std::runtime_error("cannot locate mod directory "+utf8(root));
 return root;
}
void collect_requests(const Json& mods,const fs::path& playset){
 for(auto& [i,item]:mods.items()){
  auto file=playset;
  std::string stage="enabled_mods["+i+"]";
  try{
   auto name=item.get<std::string>();
   if(name.find('\0')!=name.npos)throw std::runtime_error("NUL in descriptor name");
   file=user/fs::u8path(name);
   stage="read descriptor";
   auto root=unpacked(file);
   file=root/L"mis"/L"requires.txt";
   stage="read requests";
   if(!fs::exists(file))continue;
   auto in=reader(file);
   std::vector<std::string> keys;
   std::string s;
   while(std::getline(in,s)){
    if(s.starts_with("\xef\xbb\xbf"))s.erase(0,3);
    auto hash=s.find('#');if(hash!=s.npos)s.resize(hash);
    auto left=s.find_first_not_of(" \t\r");if(left==s.npos)continue;
    keys.push_back(s.substr(left,s.find_last_not_of(" \t\r")-left+1));
   }
   if(!in.eof())throw std::runtime_error("incomplete read");
   for(auto& key:keys){
    auto& roots=input.requests[key];
    if(std::find(roots.begin(),roots.end(),root)==roots.end())roots.push_back(root);
   }
  }catch(const std::exception& e){report(file,stage+": "+e.what());}
 }
}
void providers_from(const Json& providers,const fs::path& dir,const fs::path& index){
 for(auto& [i,row]:providers.items()){
  std::string stage="provider["+i+"]";
  try{
   auto key=row.at("capability").get<std::string>();
   if(!input.requests.contains(key))continue;
   stage+=" "+key;
   auto path=dir/dll_name(row.at("plugin").get<std::string>());
   if(std::any_of(input.packages.begin(),input.packages.end(),[&](const Package& prev){
    return prev.capability==key||CompareStringOrdinal(prev.path.c_str(),-1,path.c_str(),-1,TRUE)==CSTR_EQUAL;
   }))throw std::runtime_error("duplicate provider for "+utf8(path));
   Package p{key,path,check_file(path,row,"dll")};
   auto words=fs::path(path).concat(L".words");
   if(row.contains("words")||fs::exists(words)){
    p.words=check_file(words,row,"words");
    if(!read_words(path,p.declarations))throw std::runtime_error("cannot parse declarations in "+utf8(words));
   }
   input.packages.push_back(std::move(p));
  }catch(const std::exception& e){report(index,stage+": "+e.what());}
 }
 for(auto& [key,roots]:input.requests){
  if(std::none_of(input.packages.begin(),input.packages.end(),[&](const Package& p){return p.capability==key;}))
   for(auto& root:roots)report(root/L"mis"/L"requires.txt","resolve request: no available provider for "+key);
 }
}
}
const Inputs* select_packages() noexcept {
 fs::path file;
 std::string stage="locate executable";
 try{
  auto misdir=module_path(nullptr).parent_path()/L"mis";
  file=misdir/L"plugins.json";
  stage="read index";
  auto config=read_json(file,"providers");
  stage="resolve -userdir";
  user=user_directory();
  auto playset=user/L"dlc_load.json";
  stage="read playset";
  file=playset;
  auto data=read_json(playset,"enabled_mods");
  collect_requests(data.at("enabled_mods"),playset);
  input.installation=misdir;
  file=misdir/L"plugins.json";
  stage="select providers";
  providers_from(config.at("providers"),misdir/L"plugins",file);
  if(input.packages.empty()){
   if(input.requests.empty())report(playset,"no capabilities requested");
   return nullptr;
  }
  if(!anchor::install(misdir))return nullptr;
  stage="load platform";
  supply(misdir,config.at("platform"));
  std::erase_if(input.packages,[](Package& p){
   try{
    FARPROC entry{};
    p.image=load_entry(p.path,"mis_plugin",entry);
    p.entry=reinterpret_cast<life::Entry>(entry);
    diagnostic(("loaded capability "+p.capability+" -> "+utf8(p.path.filename())).c_str());
    return false;
   }catch(const std::exception& e){report(p.path,"load "+p.capability+": "+e.what());return true;}
  });
  return input.packages.empty()?nullptr:&input;
 }catch(const std::exception& e){report(file,stage+": "+e.what());return nullptr;}
 catch(...){report(file,stage+": unexpected exception");return nullptr;}
}
}
