// SPDX-License-Identifier: MIT
#pragma once
#include <filesystem>
#include "../../core/resources.h"
#include <windows.h>
#include <process.h>
#include <nlohmann/json.hpp>
#include <memory>
#include <atomic>

namespace mail {
bool decode(std::string_view bytes,const std::string& id,const std::string& channel,std::string& result){
    using Json=nlohmann::json;
    if(bytes.find('\0')!=bytes.npos)return false;
    auto packet=Json::parse(bytes,nullptr,false);
    if(!packet.is_object()||packet.size()!=4||!packet.contains("lines")||
       packet["type"]!="mis.text.response"||packet["request_id"]!=id||packet["channel"]!=channel)return false;
    const auto& lines=packet["lines"];
    if(!lines.is_array()||lines.empty()||lines.size()>2)return false;
    std::string body;
    for(const auto& value:lines){
        if(!value.is_string())return false;
        const auto& part=value.get_ref<const std::string&>();
        if(part.find_first_not_of(' ')==part.npos||part.find_first_of("\\[]${}|")!=part.npos||
           part.find("§")!=part.npos)return false;
        for(unsigned char c:part)if(c<32||c==127)return false;
        if(!body.empty())body+='\n';
        body+=part;
    }
    result.swap(body);
    return true;
}
struct Job {
    std::string request,channel;
    std::atomic<bool> cancel{false};
    std::atomic<unsigned> state{0};
};
inline std::filesystem::path game_root(){
    try{return mis::session_input::module_path(nullptr).parent_path();}
    catch(const std::system_error& e){
        // Without the executable directory we cannot locate mis.log.
        OutputDebugStringA(("posttext cannot locate the game directory because GetModuleFileNameW failed (Windows error "+
                            std::to_string(e.code().value())+").\n").c_str());
        return {};
    }
}
inline std::filesystem::path directory(){
    auto root=game_root();
    if(root.empty())return {};
    namespace fs=std::filesystem;
    auto box=root/L"mis/mailbox";
    std::error_code ec;
    if(!fs::is_directory(box,ec))return {};
    auto base=fs::canonical(root,ec);
    if(ec)return {};
    auto inside=[&](const fs::path& path){
        auto rel=path.lexically_relative(base);
        return !rel.empty() && *rel.begin()!=L".." && rel!=L".";
    };
    auto install=fs::canonical(box.parent_path(),ec);
    if(!ec && inside(install)){
        base=install;
        auto resolved=fs::canonical(box,ec);
        if(!ec && inside(resolved))return resolved;
    }
    std::ofstream(root/"mis.log",std::ios::app)
        <<"posttext rejected "<<mis::session_input::utf8(box)<<": outside declared directory or unresolved\n";
    return {};
}
enum class Status { missing, invalid, valid, retired };
Status read_reply(const std::filesystem::path& path,const std::string& id,
                  const std::string& channel,std::string& result){
    HANDLE f=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_DELETE,
                         nullptr,OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
    if(f==INVALID_HANDLE_VALUE)return Status::missing;
    std::unique_ptr<void,decltype(&CloseHandle)> handle(f,CloseHandle);
    BY_HANDLE_FILE_INFORMATION info{};
    if(!GetFileInformationByHandle(f,&info)||
       (info.dwFileAttributes&(FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_DIRECTORY)))return Status::invalid;
    std::string bytes;
    char chunk[16384];
    for(;;){
        DWORD n{};
        if(!ReadFile(f,chunk,sizeof chunk,&n,nullptr))return Status::invalid;
        if(!n)break;
        bytes.append(chunk,n);
    }
    return decode(bytes,id,channel,result)?Status::valid:Status::invalid;
}
// Join cancellation with the final rename only. A retired worker cannot
// publish an unaccounted request after the next service takes its snapshot.
inline SRWLOCK publication=SRWLOCK_INIT;
inline void cancel(Job& job) noexcept {
    AcquireSRWLockExclusive(&publication);
    job.cancel.store(true);
    ReleaseSRWLockExclusive(&publication);
}
bool publish(Job& j){
    const auto& id=j.request;
    auto msg=R"({"type":"mis.text.request","request_id":")"+id+
        R"(","channel":")"+j.channel+"\"}\n";
    auto root=directory();
    if(root.empty())return false;
    auto temp=root/(id+".writing"),request=root/(id+".request");
    if(j.cancel.load())return false;
    HANDLE f=CreateFileW(temp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(f==INVALID_HANDLE_VALUE)return false;
    size_t pos=0;
    while(pos<msg.size()){
        DWORD n{};
        auto count=(std::min)(msg.size()-pos,size_t(MAXDWORD));
        if(!WriteFile(f,msg.data()+pos,DWORD(count),&n,nullptr)||!n)break;
        pos+=n;
    }
    CloseHandle(f);
    AcquireSRWLockShared(&publication);
    bool sent=pos==msg.size()&&!j.cancel.load()&&MoveFileW(temp.c_str(),request.c_str());
    ReleaseSRWLockShared(&publication);
    if(!sent)DeleteFileW(temp.c_str());
    return sent;
}
unsigned __stdcall worker(void* ptr) noexcept {
    std::unique_ptr<std::shared_ptr<Job>> ref(static_cast<std::shared_ptr<Job>*>(ptr));
    Job& j=**ref;
    bool ok=false;
    try {ok=publish(j);} catch(...){}
    j.state.store(ok?1u:2u,std::memory_order_release);
    return 0;
}
}
