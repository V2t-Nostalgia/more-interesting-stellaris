// SPDX-License-Identifier: MIT
#pragma once
#include <filesystem>
#include <windows.h>
#include <process.h>
#include <array>
#include <string>
#include <string_view>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <atomic>

#include <cstring>
namespace mail {

struct Reply {std::string body;};
// Canonical, unescaped subset of the M-010 peer's compact UTF-8 output.
// No generic JSON, object coercion, key search or evaluation.
struct Cursor {
    std::string_view s;
    bool eat(std::string_view token){
        if(s.substr(0,token.size())!=token)return false;
        s.remove_prefix(token.size());return true;
    }
    bool text(std::string& value,size_t limit){
        auto n=s.find('"');
        if(!n||n>limit)return false;
        auto part=s.substr(0,n);
        if(!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,part.data(),int(n),nullptr,0))return false;
        if(part.find_first_of("\\[]${}|")!=part.npos || part.find("§")!=part.npos)return false;
        bool content=false;
        for(unsigned char c:part){
            if(c<32||c==127)return false;
            if(c!=' ')content=true;
        }
        value.assign(part);s.remove_prefix(n+1);return content;
    }
};
bool decode(std::string_view line,const std::string& id,const std::string& channel,Reply& r){
    Cursor c{line};
    std::string first,second;
    if(!c.eat(R"({"type":"mis.text.response","request_id":")")||!c.eat(id)||
       !c.eat(R"(","channel":")")||!c.eat(channel)||
       !c.eat(R"(","lines":[")")||!c.text(first,192))return false;
    if(c.eat(R"(,")")&&!c.text(second,192))return false;
    if(c.s!="]}\n")return false;
    r.body=first;
    if(!second.empty())r.body+="\n"+second;
    return true;
}
struct Job {
    std::string request,channel;
    std::atomic<bool> cancel{false};
    DWORD tid{};
    Reply result;
    std::atomic<unsigned> state{0};
    bool ok=false;
};
inline std::filesystem::path directory(){
    wchar_t file[MAX_PATH]{};
    auto count=GetModuleFileNameW(nullptr,file,MAX_PATH);
    if(!count || count>=MAX_PATH)return {};
    auto root=std::filesystem::path(file).parent_path();
    for(auto part:{L"mis",L"mailbox"}){
        root/=part;
        auto attr=GetFileAttributesW(root.c_str());
        if(attr==INVALID_FILE_ATTRIBUTES || (attr&FILE_ATTRIBUTE_REPARSE_POINT) ||
           !(attr&FILE_ATTRIBUTE_DIRECTORY))return {};
    }
    return root;
}
const char* exchange(Job& j){
    const auto& id=j.request;
    auto msg=R"({"type":"mis.text.request","request_id":")"+id+
        R"(","channel":")"+j.channel+"\"}\n";
    auto root=directory();
    if(root.empty())return "bad-directory";
    auto temp=root/(id+".writing"),request=root/(id+".request"),reply=root/(id+".sent");
    if(j.cancel.load())return "cancelled";
    HANDLE f=CreateFileW(temp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(f==INVALID_HANDLE_VALUE)return "request-open";
    DWORD n{};auto ok=WriteFile(f,msg.data(),DWORD(msg.size()),&n,nullptr);
    CloseHandle(f);
    if(!ok||n!=msg.size()||!MoveFileW(temp.c_str(),request.c_str()))return "request-failed";
    const auto until=GetTickCount64()+5000;
    for(;;){
        if(j.cancel.load())return "cancelled";
        if(GetTickCount64()>=until)return "timeout";
        f=CreateFileW(reply.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
        if(f!=INVALID_HANDLE_VALUE)break;
        if(GetLastError()!=ERROR_FILE_NOT_FOUND)return "read-error";
        Sleep(10);
    }
    char buf[4097];BY_HANDLE_FILE_INFORMATION info{};
    ok=GetFileInformationByHandle(f,&info)&&!(info.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT)&&
        !info.nFileSizeHigh&&info.nFileSizeLow<=4096&&ReadFile(f,buf,sizeof buf,&n,nullptr)&&n==info.nFileSizeLow;
    CloseHandle(f);
    if(!ok)return "bad-file";
    std::string bytes(buf,n);
    if(bytes.empty())return "empty";
    if(bytes.back()!='\n')return "truncated";
    if(bytes.find('\n')!=bytes.size()-1)return "multiple";
    if(!decode(bytes,id,j.channel,j.result))return "invalid";
    j.ok=true;return "valid";
}
unsigned __stdcall worker(void* ptr) noexcept {
    std::unique_ptr<std::shared_ptr<Job>> ref(static_cast<std::shared_ptr<Job>*>(ptr));
    Job& j=**ref;
    j.tid=GetCurrentThreadId();
    const char* reason="startup";
    try {reason=exchange(j);} catch(...){reason="exception";}
    if(j.cancel.load()){j.ok=false;reason="cancelled";}
    (void)reason;
    j.state.store(j.ok?1u:2u,std::memory_order_release);
    return 0;
}
}
