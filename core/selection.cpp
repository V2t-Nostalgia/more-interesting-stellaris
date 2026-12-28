// SPDX-License-Identifier: MPL-2.0
#include <windows.h>
#include <shlobj.h>
#include <list>
#include <sstream>
#include <map>
#include "media/film.h"
#include "sources.h"
#include "word_file.h"
namespace mis::media::film {
namespace {
namespace fs=std::filesystem;
Inputs input;
auto& user=input.user;
auto& scripts=input.scripts;
auto& movie=input.movie;
auto& controls=input.controls;
auto& controls_root=input.controls_root;
bool active{};
struct Approved {std::string dll,words;std::vector<mis::Expected> declarations;};
std::map<std::wstring,Approved> approved;
bool relative(const std::string& key){
 if(key.empty()||key[0]=='/'||key.find_first_of(":\\")!=key.npos||key.find('\0')!=key.npos)return false;
 for(auto& p:fs::u8path(key))if(p.has_root_path()||p.empty()||p=="."||p=="..")return false;
 return true;
}
bool supply(const fs::path& dir,const nlohmann::json& platform){
 auto file=fs::u8path(platform.at("file").get<std::string>());
 if(file.native().find(L':')!=std::wstring::npos||file.has_parent_path()||file.extension()!=L".dll")return false;
 auto path=dir/file;
 auto hash=platform.at("sha").get<std::string>();
 if(!session_input::pinned(path,hash.c_str()))return false;
 auto h=LoadLibraryExW(path.c_str(),nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);
 wchar_t actual[MAX_PATH]{}; HMODULE owner{};
 if(!h||!GetModuleFileNameW(h,actual,MAX_PATH)||path!=actual)return false;
 auto fn=GetProcAddress(h,"mis_supply");
 return fn && GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
   reinterpret_cast<LPCWSTR>(fn),&owner) && owner==h &&
   reinterpret_cast<Supply>(fn)(engine,input,sources) && sources;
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
bool verify_plugin(const wchar_t* p) noexcept try{
 auto it=approved.find(fs::path(p).filename().wstring());
 if(!active || it==approved.end())return false;
 auto& item=it->second;
 return session_input::pinned(p,item.dll.c_str()) &&
  (item.words.empty()||session_input::pinned(fs::path(p).concat(L".words"),item.words.c_str()));
}catch(...){return false;}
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
 if(!session_input::regular(parent,true)||!session_input::regular(root,true)||
    !session_input::regular(root/L"mis",true))return {};
 return root;
}
using Requests=std::map<std::string,std::vector<fs::path>>;
Requests requested(const Json& mods,const Json& providers,const fs::path& game){
 Requests wanted;
 for(auto& item:mods){
  if(!item.is_string())continue;
  auto root=unpacked(fs::u8path(item.get<std::string>()),game);
  if(root.empty())continue;
  auto dir=root/L"mis";
  auto want=[&](const std::string& key){
   for(auto& p:providers)if(p.at("capability")==key || (p.contains("service") && p.at("service").at("capability")==key)){
    auto& paths=wanted[key];
    if(std::find(paths.begin(),paths.end(),root)==paths.end())paths.push_back(root);
    break;
   }
  };
  auto req=dir/L"requires.txt";
  if(!session_input::regular(req))continue;
  std::ifstream input(req,std::ios::binary);
  std::string s;
  while(std::getline(input,s)){
   if(s.starts_with("\xef\xbb\xbf"))s.erase(0,3);
   auto hash=s.find('#');if(hash!=s.npos)s.resize(hash);
   auto left=s.find_first_not_of(" \t\r");if(left==s.npos)continue;
   want(s.substr(left,s.find_last_not_of(" \t\r")-left+1));
  }
 }
 return wanted;
}
}
std::span<const Publisher> verified_publishers() noexcept try{
 static std::vector<Publisher> rows;
 if(active)return rows;
 wchar_t exe[MAX_PATH]{};auto n=GetModuleFileNameW(nullptr,exe,MAX_PATH);
 if(!n||n>=MAX_PATH)return {};
 auto game=fs::path(exe).parent_path(),misdir=game/L"mis",plugins=misdir/L"plugins",index=misdir/L"plugins.json";
 user=user_directory();
 for(auto p:{game,misdir,plugins,misdir/L"profiles",user,user/L"mod"})
  if(!session_input::regular(p,true))return {};
 if(!session_input::regular(index))return {};
 const auto config=read_json(index);
 auto providers=config.at("providers");
 if(!providers.is_array())return {};
 // Optional installed services belong to the installation, never to a Mod path.
 if(config.contains("services")){
  auto key=config.at("services").get<std::string>();
  if(!relative(key))return {};
  auto file=misdir/fs::u8path(key);
  if(fs::exists(file)){
   for(auto dir=file.parent_path();dir!=misdir;dir=dir.parent_path())
    if(!session_input::regular(dir,true))return {};
   const auto services=read_json(file);
   if(!services.is_object())return {};
   for(auto& row:providers){
    auto name=row.at("capability").get<std::string>();
    if(services.contains(name))row["service"]=services.at(name);
   }
  }
 }
 auto mods=read_json(user/L"dlc_load.json").at("enabled_mods");
 if(!mods.is_array())return {};
 const auto wanted=requested(mods,providers,game);
 for(const auto& entry:providers){
  auto key=entry.at("capability").get<std::string>();
  auto match=wanted.find(key);
  if(match==wanted.end())continue;
  const auto& roots=match->second;
  auto root=roots.back();
  auto [it,ok]=approved.try_emplace(fs::u8path(entry.at("plugin").get<std::string>()).wstring());
  if(!ok)return {};
  auto& [file,item]=*it;
  item.dll=entry.at("dll").get<std::string>();
  if(file.find_first_of(L":/\\")!=file.npos||fs::path(file).extension()!=L".dll")return {};
  auto plugin=plugins/file;
  if(!session_input::pinned(plugin,item.dll.c_str()))return {};
  const bool boxes=entry.contains("resource");
  if(boxes){
   if(!controls.empty())return {};
   if(roots.size()!=1)return {};
   controls_root=root;
   input.resource=entry.at("resource").get<std::string>();
   if(!relative(input.resource))return {};
   auto file=root/fs::u8path(input.resource);
   for(auto dir=file.parent_path();dir!=root;dir=dir.parent_path())if(!session_input::regular(dir,true))return {};
   if(fs::file_size(file)>4096||!session_input::regular(file))return {};
   std::ifstream stream(file,std::ios::binary);
   controls.assign(std::istreambuf_iterator<char>(stream),{});
   if(controls.empty())return {};
  }
  if(entry.contains("service") && wanted.contains(entry.at("service").at("capability").get<std::string>())){
   const auto& owners=wanted.at(entry.at("service").at("capability").get<std::string>());
   if(std::find(owners.begin(),owners.end(),root)!=owners.end()){
   auto& desc=entry.at("service");
   auto relative=fs::u8path(desc.at("file").get<std::string>());
   if(relative.has_parent_path()||relative.native().find(L':')!=std::wstring::npos||relative.extension()!=L".dll")return {};
   auto image=misdir/fs::u8path(config.at("services").get<std::string>()).parent_path()/relative;
   auto hash=desc.at("sha").get<std::string>();
   if(!session_input::regular(image.parent_path(),true)||hash.size()!=64||!session_input::pinned(image,hash.c_str()))return {};
   for(auto& prior:input.services)if(fs::equivalent(prior.image,image))return {};
   input.services.push_back({image,hash});
   }
  }
  bool film=entry.at("movie").get<bool>();
  if(film){
   if(movie)return {};
   movie=true;input.roots=roots;
   input.directories=entry.at("directories").get<std::vector<std::string>>();
   for(auto& dir:input.directories)if(!relative(dir))return {};
   input.stream=entry.at("stream").get<std::string>();
   input.suffix=entry.at("suffix").get<std::string>();
   if(input.suffix.empty()||std::find(input.directories.begin(),input.directories.end(),input.stream)==input.directories.end())return {};
  }else{
   item.words=entry.at("words").get<std::string>();
   if(!session_input::pinned(fs::path(plugin).concat(L".words"),item.words.c_str())||!read_words(plugin,item.declarations))return {};
   // Preserve the existing local presentation effect fence without generated example rows.
   if(boxes)for(auto& w:item.declarations){
    if(w.trigger || (w.scopes & ~uint64_t{6}))return {};
    w.world_effect=true;
   }
   scripts.push_back({file.c_str(),item.declarations});
  }
  diagnostic(("enabled capability "+key+" -> "+plugin.filename().string()).c_str());
  rows.push_back({file,verify_plugin,film,boxes?+[](HMODULE h,life::Entry e) noexcept{return sources.present(h,e);}:nullptr,item.declarations});
 }
 if(rows.empty()||!supply(misdir,config.at("platform")))return {};
 active=!rows.empty();
 return rows;
}catch(...){diagnostic("playset input rejected");return {};}

}
