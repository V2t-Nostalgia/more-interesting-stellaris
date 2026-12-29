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
bool supply(const fs::path& dir,const nlohmann::json& platform){
 auto file=fs::u8path(platform.at("file").get<std::string>());
 if(file.native().find(L':')!=std::wstring::npos||file.has_parent_path()||file.extension()!=L".dll")return false;
 auto path=dir/file;
 auto hash=platform.at("sha").get<std::string>();
 if(!session_input::pinned(path,hash.c_str()))return false;
 auto h=LoadLibraryExW(path.c_str(),nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);
 wchar_t actual[MAX_PATH]{}; HMODULE owner{};
 if(!h||!GetModuleFileNameW(h,actual,MAX_PATH)||path!=actual)return false;
 anchor::loaded(h);
 auto fn=GetProcAddress(h,"mis_supply");
 return fn && GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
   reinterpret_cast<LPCWSTR>(fn),&owner) && owner==h &&
   reinterpret_cast<Supply>(fn)(engine,sources) && sources;
}
using Json=nlohmann::json;
fs::path user_directory(){
 int count{};auto argv=CommandLineToArgvW(GetCommandLineW(),&count);
 if(!argv)return {};
 struct Drop {LPWSTR* p;~Drop(){LocalFree(p);}} drop{argv};
 fs::path d;
 for(int i=1;i<count;i++){
  std::wstring a=argv[i];
  if(!a.starts_with(L"-userdir"))continue;
  if(!d.empty()||!a.starts_with(L"-userdir="))return {};
  d=a.substr(9);if(!d.is_absolute())return {};
 }
 if(!d.empty())return d;
 PWSTR docs{};
 if(FAILED(SHGetKnownFolderPath(FOLDERID_Documents,KF_FLAG_DONT_VERIFY,nullptr,&docs)))return {};
 fs::path folder(docs);CoTaskMemFree(docs);
 return folder/L"Paradox Interactive"/L"Stellaris";
}
Json read_json(const fs::path& p){
 if(!session_input::regular(p)||fs::file_size(p)>1048576)return {};
 std::ifstream f(p,std::ios::binary);return Json::parse(f);
}
fs::path unpacked(const fs::path& external,const fs::path& game){
 if(external.parent_path()!=L"mod" || external.extension()!=L".mod" ||
    external.filename().wstring().find(L':')!=std::wstring::npos)return {};
 auto file=user/external;
 if(!session_input::regular(file)||fs::file_size(file)>65536)return {};
 std::ifstream f(file,std::ios::binary);
 std::string line;fs::path root;
 while(std::getline(f,line)){
  if(line.starts_with("\xef\xbb\xbf"))line.erase(0,3);
  auto first=line.find_first_not_of(" \t");
  if(first==line.npos||line.compare(first,4,"path"))continue;
  auto eq=line.find_first_not_of(" \t",first+4);
  if(eq==line.npos||line[eq]!='=')continue;
  auto a=line.find_first_not_of(" \t",eq+1);
  if(!root.empty()||a==line.npos||line[a]!='"')return {};
  auto b=line.find('"',a+1);
  if(b==line.npos||b==a+1||line.find('\0')!=line.npos)return {};
  auto tail=line.find_first_not_of(" \t\r",b+1);
  if(tail!=line.npos&&line[tail]!='#')return {};
  auto path=fs::u8path(line.substr(a+1,b-a-1));
  if(path.is_relative())path=user/path;
  root=path.lexically_normal();
  if(!root.has_filename())root=root.parent_path();
 }
 if(root.empty()||!root.is_absolute()||root.native().starts_with(L"\\\\")||
    root.filename().wstring().find(L':')!=std::wstring::npos)return {};
 auto parent=root.parent_path();
 auto ws=game.parent_path().parent_path()/L"workshop/content/281990";
 if(parent!=user/L"mod" && parent!=ws)return {};
 if(!session_input::regular(parent,true)||!session_input::regular(root,true))return {};
 return root;
}
void collect_requests(const Json& mods,const fs::path& game){
 for(const auto& item:mods){
  if(!item.is_string())continue;
  auto root=unpacked(fs::u8path(item.get<std::string>()),game);
  if(root.empty())continue;
  anchor::mods.push_back(root);
  if(!session_input::regular(root/L"mis",true))continue;
  auto req=root/L"mis"/L"requires.txt";
  if(!session_input::regular(req))continue;
  std::ifstream in(req,std::ios::binary);
  std::string s;
  while(std::getline(in,s)){
   if(s.starts_with("\xef\xbb\xbf"))s.erase(0,3);
   auto hash=s.find('#');if(hash!=s.npos)s.resize(hash);
   auto left=s.find_first_not_of(" \t\r");if(left==s.npos)continue;
   auto& roots=input.requests[s.substr(left,s.find_last_not_of(" \t\r")-left+1)];
   if(std::find(roots.begin(),roots.end(),root)==roots.end())roots.push_back(root);
  }
 }
}
bool intact(const Package& p){
 return session_input::pinned(p.path,p.digest.c_str()) && (p.words.empty() ||
   session_input::pinned(fs::path(p.path).concat(L".words"),p.words.c_str()));
}
bool open(Package& p){
 if(!intact(p))return false;
 auto h=LoadLibraryExW(p.path.c_str(),nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);
 if(!h)return false;
 auto entry=GetProcAddress(h,"mis_plugin");
 wchar_t actual[MAX_PATH]{};HMODULE owner{};
 auto n=GetModuleFileNameW(h,actual,MAX_PATH);
 if(!n || n>=MAX_PATH || p.path!=actual || !entry ||
    !GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       reinterpret_cast<LPCWSTR>(entry),&owner) || owner!=h){
  FreeLibrary(h);return false;
 }
 p.image=h;p.entry=reinterpret_cast<life::Entry>(entry);
 diagnostic(("loaded capability "+p.capability+" -> "+p.path.filename().string()).c_str());
 return true;
}
}
const Inputs* select_packages() noexcept try{
 wchar_t exe[MAX_PATH]{};auto n=GetModuleFileNameW(nullptr,exe,MAX_PATH);
 if(!n||n>=MAX_PATH)return {};
 auto game=fs::path(exe).parent_path(),misdir=game/L"mis",plugins=misdir/L"plugins",index=misdir/L"plugins.json";
 user=user_directory();
 for(auto p:{game,misdir,plugins,misdir/L"profiles",user,user/L"mod"})
  if(!session_input::regular(p,true))return {};
 if(!session_input::regular(index))return {};
 const auto config=read_json(index);
 const auto& providers=config.at("providers");
 auto mods=read_json(user/L"dlc_load.json").at("enabled_mods");
 if(!providers.is_array()||!mods.is_array())return nullptr;
 collect_requests(mods,game);
 input.installation=misdir;
 for(auto& row:providers){
  if(!row.is_object()||!row.contains("capability")||!row["capability"].is_string()){
   diagnostic("ignored provider without capability");continue;
  }
  auto key=row.at("capability").get<std::string>();
  if(!input.requests.contains(key))continue;
  auto disable=[&](const char* why){diagnostic(("disabled capability "+key+": "+why).c_str());};
  try{
   auto name=row.at("plugin").get<std::string>();
   if(name.size()<5||name.size()>255||!name.ends_with(".dll")||
      name.substr(0,name.size()-4).find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-")!=name.npos){
    disable("invalid file name");continue;
   }
   auto path=plugins/name;
   if(std::any_of(input.packages.begin(),input.packages.end(),[&](const Package& prev){
    return prev.capability==key||CompareStringOrdinal(prev.path.c_str(),-1,path.c_str(),-1,TRUE)==CSTR_EQUAL;
   })){disable("duplicate provider row");continue;}
   Package p{key,path,row.at("dll").get<std::string>(),row.value("words",std::string{})};
   if(!intact(p)){disable("image or words digest mismatch");continue;}
   if(row.contains("words")&&(p.words.empty()||!read_words(path,p.declarations))){
    disable("invalid word declarations");continue;
   }
   input.packages.push_back(std::move(p));
  }catch(...){disable("invalid provider data");}
 }
 if(input.packages.empty()||!anchor::install(misdir))return nullptr;
 if(!supply(misdir,config.at("platform"))){
  diagnostic("MIS disabled: platform supply failed");return nullptr;
 }
 std::erase_if(input.packages,[](Package& p){
  try{if(open(p))return false;}catch(...){}
  diagnostic(("disabled capability "+p.capability+": load or entry failed").c_str());
  return true;
 });
 return input.packages.empty()?nullptr:&input;
}catch(...){diagnostic("playset input rejected");return nullptr;}
}
