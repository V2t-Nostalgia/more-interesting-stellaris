// SPDX-License-Identifier: MIT
#pragma once
#include <filesystem>
#include <windows.h>
#include <process.h>
#include <charconv>
#include <vector>
#include <string>
#include <string_view>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <atomic>

#include <cstring>
#ifndef MAIL_TRACE
#define MAIL_TRACE(...) ((void)0)
#define MAIL_OBSERVE(...) ((void)0)
#define MAIL_INIT() true
#endif
namespace mail {

constexpr size_t response_limit=4096;
struct Reply {
    std::string body;
    unsigned width{},height{};
    std::vector<unsigned char> pixels;
};
// Canonical, unescaped subset of the M-010 peer's compact UTF-8 output.
// No generic JSON, object coercion, key search or evaluation.
struct Cursor {
    std::string_view s;
    bool eat(std::string_view token){
        if(s.substr(0,token.size())!=token)return false;
        s.remove_prefix(token.size());return true;
    }
    bool dimension(unsigned& value){
        if(s.empty() || s.front()<'1' || s.front()>'9')return false;
        const char* end=s.data()+s.size();
        auto result=std::from_chars(s.data(),end,value);
        if(result.ec!=std::errc{})return false;
        s.remove_prefix(result.ptr-s.data());
        return true;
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
inline int digit(char c){return c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:-1;}
bool decode(std::string_view line,const std::string& id,const std::string& channel,Reply& r){
    if(line.size()>response_limit)return false;
    Cursor c{line};

    if(!c.eat(R"({"type":"mis.mailbox.response","request_id":")")||!c.eat(id)||
       !c.eat(R"(","channel":")")||!c.eat(channel)||
       !c.eat(R"(","body":")")||!c.text(r.body,384)||
       !c.eat(R"(,"image":{"width":)") || !c.dimension(r.width) ||
       !c.eat(R"(,"height":)") || !c.dimension(r.height) ||
       !c.eat(R"(,"rgba":")"))return false;
    // Two hex digits per byte, four bytes per pixel. Bound before multiplying.
    if(c.s.size()<4 || r.width>(c.s.size()-4)/8/r.height)return false;
    const size_t bytes=size_t(r.width)*r.height*4;
    if(c.s.size()!=bytes*2+4)return false;
    r.pixels.resize(bytes);
    for(auto& v:r.pixels){
        int a=digit(c.s[0]),b=digit(c.s[1]);
        if(a<0||b<0)return false;
        v=static_cast<unsigned char>(a*16+b);c.s.remove_prefix(2);
    }
    return c.s=="\"}}\n";
}
struct Job {
    std::string request,channel;
    std::atomic<bool> cancel{false};
    uint64_t ticket{};
    DWORD tid{};
    Reply result;
    std::atomic<unsigned> state{0};
    bool ok=false;
};
const char* exchange(Job& j){
    const auto& id=j.request;
    auto msg=R"({"type":"mis.mailbox.request","request_id":")"+id+
        R"(","channel":")"+j.channel+"\"}\n";
    std::wstring file(256,L'\0');
    for(;;){
        auto count=GetModuleFileNameW(nullptr,file.data(),static_cast<DWORD>(file.size()));
        if(!count)return "missing-directory";
        if(count<file.size()){file.resize(count);break;}
        file.resize(file.size()*2);
    }
    namespace fs=std::filesystem;
    std::error_code ec;
    auto root=fs::canonical(fs::path(file).parent_path(),ec);
    if(ec)return "bad-directory";
    for(auto part:{L"mis",L"mailbox"}){
        auto next=fs::canonical(root/part,ec);
        if(ec || !fs::is_directory(next,ec))return "bad-directory";
        auto rel=next.lexically_relative(root);
        if(rel.empty() || rel==L"." || *rel.begin()==L"..")return "bad-directory";
        root=next;
    }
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
    char buf[response_limit+1];BY_HANDLE_FILE_INFORMATION info{};
    ok=GetFileInformationByHandle(f,&info)&&!(info.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT)&&
        !info.nFileSizeHigh&&info.nFileSizeLow<=response_limit&&ReadFile(f,buf,sizeof buf,&n,nullptr)&&n==info.nFileSizeLow;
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
    [[maybe_unused]] const auto id=j.ticket;
    MAIL_TRACE(reason,id);
    if(j.ok){
        const auto until=GetTickCount64()+8000;
        j.state.store(1,std::memory_order_release);
        MAIL_TRACE("offered",id);
        while(!j.cancel.load() && j.state.load()==1 && GetTickCount64()<until)Sleep(10);
        unsigned expected=1;
        if(j.state.compare_exchange_strong(expected,3))
            MAIL_TRACE(j.cancel.load()?"revoked":"expired",id);
    }
    ref.reset();
    MAIL_TRACE("retired",id);
    return 0;
}
}
