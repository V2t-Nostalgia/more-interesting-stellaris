// SPDX-License-Identifier: MIT
#define MIS_BUILD_PLUGIN
#include <mis/mis.h>
#include "wire.hpp"
#include <bcrypt.h>
#include <map>
#include <vector>

extern "C" __declspec(dllexport) const char* control_resource() noexcept { return "mis/controls.txt"; }

namespace {
using namespace mail;
using Task=std::shared_ptr<Job>;
using Controls=std::vector<std::pair<std::string,std::string>>;
using Audience=bool (*)(mis_ref) noexcept;
Audience local{};
std::map<size_t,Controls> works;
const mis_host* api{};
struct Item {
    Task pending;
    std::string last, subscription;
    HANDLE changes=INVALID_HANDLE_VALUE;
    bool updated=false;
    ~Item(){if(changes!=INVALID_HANDLE_VALUE)FindCloseChangeNotification(changes);}
};
std::map<std::string,Item,std::less<>> posts;
DWORD owner{};
bool live{};
bool load(size_t work,const void* data,size_t size){
    if(!data||!size||size>4096)return false;
    std::string_view source(static_cast<const char*>(data),size);
    Controls list;
    while(!source.empty()){
        const auto e=source.find('\n');
        auto row=source.substr(0,e);
        source.remove_prefix(e==source.npos?source.size():e+1);
        if(row.ends_with('\r'))row.remove_suffix(1);
        const auto sep=row.find('=');
        if(!sep||sep>15||list.size()>=32)return false;
        auto name=row.substr(0,sep),key=row.substr(sep+1);
        if(name.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_")!=name.npos||
           key.empty()||key.size()>48||key.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789_.-")!=key.npos)return false;
        for(auto& a:list)if(a.first==name)return false;
        list.emplace_back(name,key);
    }
    return !list.empty() && works.try_emplace(work,std::move(list)).second;
}
void leave() noexcept {
    live=false;
    for(auto& item:posts)if(item.second.pending)item.second.pending->cancel.store(true);
    posts.clear();
}
void enter() noexcept {leave();live=true;}
Task request(const std::string& key){
    unsigned char bytes[16];
    if(BCryptGenRandom(nullptr,bytes,sizeof bytes,BCRYPT_USE_SYSTEM_PREFERRED_RNG))return {};
    auto job=std::make_shared<Job>();
    job->channel=key;
    for(auto v:bytes){
        constexpr char digits[]="0123456789abcdef";
        job->request+=digits[v>>4];job->request+=digits[v&15];
    }
    auto arg=new Task(job);
    auto thread=reinterpret_cast<HANDLE>(_beginthreadex(nullptr,0,worker,arg,0,nullptr));
    if(!thread){delete arg;return {};}
    CloseHandle(thread);return job;
}
// Only a complete, valid response can replace the last displayed text.
void receive(Item& item){
    auto& job=item.pending;
    if(!job)return;
    auto state=job->state.load(std::memory_order_acquire);
    if(!state)return;
    if(state==1&&!item.updated)item.last=job->result.body;
    job.reset();
}
// Arm before publishing the request. A closed page needs no polling.
void start(Item& item,const std::string& key){
    auto root=directory();
    if(root.empty())return;
    if(item.changes==INVALID_HANDLE_VALUE)
        item.changes=FindFirstChangeNotificationW(root.c_str(),FALSE,FILE_NOTIFY_CHANGE_FILE_NAME);
    auto task=request(key);
    if(!task)return;
    item.subscription=task->request;
    item.updated=false;
    item.pending=std::move(task);
}
void latest(Item& item,const std::string& key){
    if(item.subscription.empty()||item.changes==INVALID_HANDLE_VALUE||
       WaitForSingleObject(item.changes,0)!=WAIT_OBJECT_0)return;
    if(!FindNextChangeNotification(item.changes))return;
    auto root=directory();
    if(root.empty())return;
    auto path=root/(item.subscription+".latest");
    HANDLE f=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_DELETE,
        nullptr,OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
    if(f==INVALID_HANDLE_VALUE)return;
    char buf[4097];BY_HANDLE_FILE_INFORMATION info{};DWORD n{};
    bool valid=GetFileInformationByHandle(f,&info)&&
        !(info.dwFileAttributes&(FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_DIRECTORY))&&
        !info.nFileSizeHigh&&info.nFileSizeLow<=4096&&
        ReadFile(f,buf,sizeof buf,&n,nullptr)&&n==info.nFileSizeLow;
    CloseHandle(f);
    Reply next;
    if(valid&&decode(std::string_view(buf,n),item.subscription,key,next)){
        item.last=std::move(next.body);
        item.updated=true; // A delayed first response must not roll back a newer edition.
    }
}
void refresh(mis_call* call) noexcept {
    if(!live||GetCurrentThreadId()!=owner||!call||!local||!local(api->scope(call)))return;
    try{
        auto channel=api->arg(call,"channel");
        if(!channel)return;
        auto found=posts.find(channel);
        if(found==posts.end())return; // no requests for unseen or undeclared content
        auto& item=found->second;
        receive(item);
        if(!item.pending)start(item,found->first);
    }catch(...){}
}
}
// Private companion callbacks. Never retain a window or an engine pointer.
extern "C" __declspec(dllexport) bool control_load(size_t work,const void* data,size_t size,Audience check) noexcept try {
    if(GetCurrentThreadId()!=owner || live || !check || (local && local!=check))return false;
    if(!load(work,data,size))return false;
    local=check;
    return true;
}catch(...){return false;}
extern "C" __declspec(dllexport) const char* control_name(size_t work,unsigned i) noexcept {
    if(GetCurrentThreadId()!=owner)return nullptr;
    auto it=works.find(work);
    return it!=works.end() && i<it->second.size()?it->second[i].first.c_str():nullptr;
}
extern "C" __declspec(dllexport) const char* control_value(size_t work,unsigned i) noexcept {
    if(!control_name(work,i)||!live)return nullptr;
    try{
        const auto& key=works.at(work)[i].second;
        auto [where,fresh]=posts.try_emplace(key);
        auto& item=where->second;
        if(fresh)start(item,key);
        receive(item);
        latest(item,key);
        return item.last.empty()?nullptr:item.last.c_str();
    }catch(...){}
    return nullptr;
}
extern "C" void mis_plugin(const mis_host* h){
    if(!h||h->abi!=MIS_ABI||!h->on_world||!h->effect||!h->arg||!h->scope||owner)return;
    owner=GetCurrentThreadId();
    api=h;
    h->on_world(enter,leave);
    static constexpr mis_word word{"mis_refresh_text","country","channel:string","Refresh a visible local text channel."};
    h->effect(&word,refresh);
}
