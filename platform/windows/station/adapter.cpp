// SPDX-License-Identifier: MPL-2.0
#include <windows.h>
#include <filesystem>
#include <string>
#include <fstream>
#include <vector>
namespace fs=std::filesystem;
namespace {
struct Handle{
 HANDLE h{};
 void reset(){if(h && h!=INVALID_HANDLE_VALUE)CloseHandle(h);h=nullptr;}
 ~Handle(){reset();}
};
Handle process,writer;

void close_worker(){
 writer.reset();
 process.reset();
}

bool failure(const wchar_t* base,const char* step,const fs::path& path,DWORD code) noexcept try{
 std::string line="Local news: "+std::string(step)+" "+reinterpret_cast<const char*>(path.generic_u8string().c_str());
 if(code){
  line+=" (Windows error "+std::to_string(code)+")";
  char* message{};
  if(FormatMessageA(FORMAT_MESSAGE_ALLOCATE_BUFFER|FORMAT_MESSAGE_FROM_SYSTEM|FORMAT_MESSAGE_IGNORE_INSERTS,
      nullptr,code,MAKELANGID(LANG_ENGLISH,SUBLANG_ENGLISH_US),reinterpret_cast<char*>(&message),0,nullptr)){
   line+=" ";line+=message;LocalFree(message);
  }
 }
 for(auto& c:line)if(c=='\r'||c=='\n')c=' ';
 line+='\n';
 OutputDebugStringA(line.c_str());
 if(base)std::ofstream(fs::path(base)/L"local.log",std::ios::app)<<line;
 return false;
}catch(...){return false;}

void archive_log(const fs::path& log){
 if(!fs::is_regular_file(log))return;
 auto archive=log.parent_path()/L"service.log.previous";
 if(!MoveFileExW(log.c_str(),archive.c_str(),MOVEFILE_REPLACE_EXISTING))
  throw fs::filesystem_error("archive service log",log,std::error_code(GetLastError(),std::system_category()));
}
}
extern "C" __declspec(dllexport) void end_local() noexcept {close_worker();}
extern "C" __declspec(dllexport) bool begin_local(const wchar_t* base,const wchar_t* docs,uint32_t country) noexcept try{
 if(!base||!docs)return failure(base,"missing service or documents path",{},0);
 auto root=fs::path(base);
 auto game_log=fs::path(docs)/L"logs/game.log";
 auto start=fs::exists(game_log)?fs::file_size(game_log):0;
 if(process.h&&WaitForSingleObject(process.h,0)==WAIT_TIMEOUT){
  auto record=std::to_string(country)+" "+std::to_string(start)+"\n";
  DWORD n{};
  if(WriteFile(writer.h,record.data(),DWORD(record.size()),&n,nullptr)&&n==record.size())return true;
  failure(base,"cannot update audience, restarting",root,GetLastError());
 }
 close_worker();
 auto runner=root/L"galaxyinternet/backend.py";
 auto interpreter=runner.parent_path()/L"runtime/python.exe";
 // Keep local facts and requests writable even if the service is offline.
 auto box=root/L"mailbox";
 root=fs::canonical(root);
 fs::create_directory(box);
 // The backend expects a resolved directory. Request IDs do not identify the writer.
 box=fs::canonical(box);
 auto relative=box.lexically_relative(root);
 if(relative.empty()||relative==L"."||*relative.begin()==L"..")
  return failure(base,"mailbox resolves outside service directory",box,0);
 for(auto& path:{runner,interpreter}){
  auto flags=GetFileAttributesW(path.c_str());
  if(flags==INVALID_FILE_ATTRIBUTES)return failure(base,"cannot find or access",path,GetLastError());
  if(flags&FILE_ATTRIBUTE_DIRECTORY)return failure(base,"expected a file, found directory",path,0);
 }
 auto quote=[](const fs::path& p){return L"\""+p.wstring()+L"\"";};
 auto cmd=quote(interpreter)+L" -I -B -u -X utf8 "+quote(runner)+L" "+quote(box)+L" --log "+quote(game_log)+L" --until-eof --country "+std::to_wstring(country)+L" --start "+std::to_wstring(start);
 SECURITY_ATTRIBUTES attr{sizeof(attr),nullptr,TRUE};
 Handle input,output,log;
 if(!CreatePipe(&input.h,&output.h,&attr,0)||!SetHandleInformation(output.h,HANDLE_FLAG_INHERIT,0))
  return failure(base,"cannot prepare input pipe for",runner,GetLastError());
 // Snapshot prior request IDs before returning to the publisher. Scanning
 // in the child instead would race the first request after a successful retry.
 Handle prior;
 static uint64_t snapshot_id{};
 for(const auto& entry:fs::directory_iterator(box)){
  const auto& p=entry.path();
  if(p.extension()!=L".request")continue;
  auto id=p.stem().wstring();
  if(id.size()!=32||id.find_first_not_of(L"0123456789abcdef")!=id.npos)continue;
  if(!prior.h){
   auto file=box/(L"service."+std::to_wstring(GetCurrentProcessId())+L"."+std::to_wstring(++snapshot_id)+L".snapshot");
   prior.h=CreateFileW(file.c_str(),GENERIC_READ|GENERIC_WRITE,0,&attr,CREATE_NEW,
                       FILE_ATTRIBUTE_TEMPORARY|FILE_FLAG_DELETE_ON_CLOSE,nullptr);
   if(prior.h==INVALID_HANDLE_VALUE)return failure(base,"cannot snapshot requests",file,GetLastError());
   cmd+=L" --prior "+std::to_wstring(reinterpret_cast<uintptr_t>(prior.h));
  }
  auto row=p.stem().string();
  row+='\n';
  DWORD n{};
  if(!WriteFile(prior.h,row.data(),DWORD(row.size()),&n,nullptr)||n!=row.size())
   return failure(base,"cannot snapshot request",p,GetLastError());
 }
 auto log_path=box/L"service.log";
 archive_log(log_path);
 log.h=CreateFileW(log_path.c_str(),GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_DELETE,&attr,CREATE_NEW,0,nullptr);
 if(log.h==INVALID_HANDLE_VALUE)return failure(base,"cannot create",log_path,GetLastError());
 STARTUPINFOEXW si{};si.StartupInfo.cb=sizeof(si);
 si.StartupInfo.dwFlags=STARTF_USESTDHANDLES;si.StartupInfo.hStdInput=input.h;si.StartupInfo.hStdOutput=si.StartupInfo.hStdError=log.h;
 SIZE_T bytes{};InitializeProcThreadAttributeList(nullptr,1,0,&bytes);
 std::vector<char> attrs(bytes);si.lpAttributeList=reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(attrs.data());
 if(!InitializeProcThreadAttributeList(si.lpAttributeList,1,0,&bytes))
  return failure(base,"cannot prepare process attributes for",interpreter,GetLastError());
 HANDLE list[]{input.h,log.h,prior.h};
 PROCESS_INFORMATION pi{};
 bool ok=UpdateProcThreadAttribute(si.lpAttributeList,0,PROC_THREAD_ATTRIBUTE_HANDLE_LIST,list,prior.h?sizeof list:2*sizeof(HANDLE),nullptr,nullptr);
 auto step=ok?"cannot start":"cannot configure inherited handles for";
 if(ok)ok=CreateProcessW(interpreter.c_str(),cmd.data(),nullptr,nullptr,TRUE,DETACHED_PROCESS|EXTENDED_STARTUPINFO_PRESENT,nullptr,runner.parent_path().c_str(),&si.StartupInfo,&pi);
 auto error=GetLastError();
 DeleteProcThreadAttributeList(si.lpAttributeList);
 if(!ok)return failure(base,step,interpreter,error);
 CloseHandle(pi.hThread);process.h=pi.hProcess;
 writer.h=output.h;output.h=nullptr;
 return true;
}catch(const fs::filesystem_error& e){
 return failure(base,e.what(),e.path1(),e.code().value());
}catch(const std::exception& e){return failure(base,e.what(),{},0);}
catch(...){return failure(base,"unexpected startup error",{},0);}
