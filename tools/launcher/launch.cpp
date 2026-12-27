// SPDX-License-Identifier: MPL-2.0
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <winioctl.h>
#include <tlhelp32.h>
#include <bcrypt.h>
#include <filesystem>
#include <fstream>
#include <vector>
#include <string>
#include <stdexcept>
#include <memory>
namespace fs=std::filesystem;
using namespace std;
#include <nlohmann/json.hpp>
#include "steam.h"
#include "child.h"
using Json=nlohmann::json;
static ofstream trace;
void check(bool ok,const char* message){if(!ok)throw runtime_error(message);}
struct Handle{
    HANDLE h{};
    ~Handle(){if(h&&h!=INVALID_HANDLE_VALUE)CloseHandle(h);}
};
void plain(const fs::path& p){
    DWORD a=GetFileAttributesW(p.c_str());
    check(a!=INVALID_FILE_ATTRIBUTES && !(a&FILE_ATTRIBUTE_REPARSE_POINT),"Unexpected file or link");
}
fs::path relativeName(const string& s){
    auto p=steam::utf8(s);
    check(!p.empty()&&!p.has_root_path()&&s.find_first_of(":\\")==string::npos&&s.find(char(0))==s.npos,"Invalid package path");
    for(auto& part:p)check(!part.empty()&&part!="."&&part!=".."&&!part.native().ends_with(L'.')&&!part.native().ends_with(L' '),"Invalid path component");
    return p;
}
void copyChecked(const fs::path& from,const fs::path& to,const string& name,const string& expected){
    auto rel=relativeName(name);
    auto src=from/rel,dst=to/rel;
    for(auto p=src.parent_path();p!=from;p=p.parent_path())plain(p);
    plain(src);
    fs::create_directories(dst.parent_path());
    check(fs::copy_file(src,dst),"Cannot prepare files");
    ifstream f(dst,ios::binary);
    BCRYPT_HASH_HANDLE hashHandle{};
    check(BCryptCreateHash(BCRYPT_SHA256_ALG_HANDLE,&hashHandle,nullptr,0,nullptr,0,0)>=0,"Hash create");
    struct Drop{BCRYPT_HASH_HANDLE h;~Drop(){BCryptDestroyHash(h);}} drop{hashHandle};
    BYTE b[65536],d[32];
    while(f.read((char*)b,sizeof b) || f.gcount()){
        check(BCryptHashData(hashHandle,b,ULONG(f.gcount()),0)>=0,"Hash data");
    }
    check(f.eof() && !f.bad() && BCryptFinishHash(hashHandle,d,32,0)>=0,"Hash read");
    string hash;constexpr char dig[]="0123456789abcdef";
    for(auto v:d){hash+=dig[v>>4];hash+=dig[v&15];}
    if(hash!=expected){trace<<dst.filename().string()<<endl;throw runtime_error("Game build or package mismatch");}
}
void checkSlot(){
    Handle snap{CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0)};
    PROCESSENTRY32W e{sizeof e};check(Process32FirstW(snap.h,&e),"Process enumeration");
    bool steam=false;
    do {
        check(_wcsicmp(e.szExeFile,L"stellaris.exe")!=0,"Stellaris already running");
        if(!_wcsicmp(e.szExeFile,L"steam.exe")){DWORD a,b;
            if(ProcessIdToSessionId(e.th32ProcessID,&a)&&ProcessIdToSessionId(GetCurrentProcessId(),&b)&&a==b)steam=true;}
    }while(Process32NextW(snap.h,&e));
    check(steam,"Start Steam first");
}
void mount(const fs::path& p,const fs::path& original){
    plain(original);
    check(fs::is_directory(original)&&fs::create_directory(p),"Asset directory");
    Handle h{CreateFileW(p.c_str(),GENERIC_WRITE,0,nullptr,OPEN_EXISTING,
        FILE_FLAG_OPEN_REPARSE_POINT|FILE_FLAG_BACKUP_SEMANTICS,nullptr)};
    struct Junction{DWORD tag;WORD len,reserved,offset,size,printOffset,printSize;wchar_t names[1024];};
    Junction j{IO_REPARSE_TAG_MOUNT_POINT};
    wstring raw=L"\\??\\"+original.wstring();
    check((raw.size()+original.native().size()+2)*sizeof(wchar_t)<sizeof j.names,"Too long");
    j.size=WORD(raw.size()*2);j.printOffset=j.size+2;j.printSize=WORD(original.native().size()*2);
    j.len=8+j.printOffset+j.printSize+2;
    check(j.len<sizeof j.names,"Too long");
    memcpy(j.names,raw.c_str(),j.size);
    memcpy((BYTE*)j.names+j.printOffset,original.c_str(),j.printSize);
    DWORD n{};
    check(DeviceIoControl(h.h,FSCTL_SET_REPARSE_POINT,&j,8+j.len,nullptr,0,&n,nullptr),"Asset junction");
}
struct Slot{
    Handle gate;
    void lock(){
        gate.h=CreateMutexW(nullptr,FALSE,L"Global\\Stellaris.Package.SingleInstance");
        check(gate.h!=nullptr,"Cannot open instance mutex");
        auto state=WaitForSingleObject(gate.h,0);
        if(state==WAIT_TIMEOUT)throw runtime_error("Another instance owns the launcher");
        check(state==WAIT_OBJECT_0 || state==WAIT_ABANDONED,"Cannot acquire instance mutex");
        held=true;
    }
    bool held{};
    vector<fs::path> links;
    ~Slot(){
        for(auto& p:links)if(!RemoveDirectoryW(p.c_str()))trace<<"link cleanup failed"<<endl;
        if(held){ReleaseMutex(gate.h);trace<<"released"<<endl;}
    }
};
Json manifest(){
    auto res=FindResourceW(nullptr,MAKEINTRESOURCEW(101),MAKEINTRESOURCEW(10));
    check(res!=nullptr,"Missing launch manifest");
    auto raw=static_cast<const char*>(LockResource(LoadResource(nullptr,res)));
    check(raw!=nullptr,"Cannot read launch manifest");
    return Json::parse(raw,raw+SizeofResource(nullptr,res));
}
int launch(const fs::path& home){
    checkSlot();
    auto spec=manifest();
    auto install=steam::locate();
    if(install.empty())return 2;
    auto display=install.generic_u8string();trace<<"game source "<<string(display.begin(),display.end())<<endl;
    Slot slot;
    slot.lock();
    checkSlot();
    wchar_t buf[1024]{};
    auto sessions=home/L"sessions";fs::create_directories(sessions);plain(sessions);
    auto session=sessions/(to_wstring(GetTickCount64())+L"_"+to_wstring(GetCurrentProcessId()));
    check(fs::create_directory(session),"New session");
    trace<<"session "<<session.filename().string()<<endl;
    auto dir=session/L"case", game=dir/L"game";
    for(auto& [k,h]:spec.at("root").items())copyChecked(install,game,k,h.get<string>());
    plain(home/L"data");
    for(auto& [k,h]:spec.at("payload").items())copyChecked(home/L"data",dir,k,h.get<string>());
    auto user=dir/L"userdir";
    auto assets=spec.at("assets").get<vector<string>>();
    slot.links.reserve(assets.size());
    for(auto& label:assets){
        auto name=relativeName(label);check(name==name.filename(),"Invalid asset");
        auto p=session/L"case"/L"game"/name;
        mount(p,install/name);slot.links.push_back(p);
        check(fs::equivalent(p,install/name),"Asset identity");
    }
    auto set=[](const wchar_t* k,const wstring& v){check(SetEnvironmentVariableW(k,v.c_str()),"Environment setup");};
    for(auto name:{L"TEMP",L"TMP",L"USERPROFILE",L"APPDATA",L"LOCALAPPDATA",L"DOTNET_BUNDLE_EXTRACT_BASE_DIR"}){
        auto p=dir/name;fs::create_directories(p);set(name,p.wstring());
    }
    set(L"HOMEDRIVE",dir.root_name().wstring());set(L"HOMEPATH",(dir/L"USERPROFILE").wstring().substr(dir.root_name().native().size()));
    set(L"SteamAppId",L"281990");set(L"SteamGameId",L"281990");
    STARTUPINFOW si{sizeof si};DWORD n;
    check(GetUserObjectInformationW(GetThreadDesktop(GetCurrentThreadId()),UOI_NAME,buf,sizeof buf,&n),"Desktop");
    si.lpDesktop=buf;
    auto exe=game/L"stellaris.exe";
    wstring cmd=L"\""+exe.wstring()+L"\" \"-userdir="+user.wstring()+L"\" -windowed -skipintro -dx11";
    checkSlot();
    return runGame(exe,cmd,game,si,trace);
}
int WINAPI wWinMain(HINSTANCE,HINSTANCE,PWSTR args,int){
    try{
        wchar_t path[MAX_PATH]{};
        auto size=GetModuleFileNameW(nullptr,path,MAX_PATH);
        if(!size || size>=MAX_PATH || *args)return 2;
        auto home=fs::path(path).parent_path();
        trace.open(home/(L"start-"+to_wstring(GetCurrentProcessId())+L".log"),ios::app);
        return launch(home);
    }catch(const exception& e){auto err=GetLastError();trace<<"error "<<e.what()<<" win32 "<<err<<endl;
        MessageBoxA(nullptr,e.what(),"App",MB_ICONERROR|MB_OK);return 1;}
}
