// SPDX-License-Identifier: MIT
#define MIS_BUILD_PLUGIN
#include <mis/mis.h>
#include "wire.hpp"
#include <bcrypt.h>
#include <map>
#include <vector>

namespace {
using namespace mail;
using Task=std::shared_ptr<Job>;
std::vector<std::pair<std::string,std::string>> controls;
const mis_host* api{};
struct Item { Task pending; std::string last; };
std::map<std::string,Item,std::less<>> posts;
DWORD owner{};
bool live{};
void load(const void* data,size_t size,void*){
    if(!data||!size||size>4096)return;
    std::string_view source(static_cast<const char*>(data),size);
    decltype(controls) list;
    while(!source.empty()){
        const auto e=source.find('\n');
        auto row=source.substr(0,e);
        source.remove_prefix(e==source.npos?source.size():e+1);
        if(row.ends_with('\r'))row.remove_suffix(1);
        const auto sep=row.find('=');
        if(!sep||sep>15||list.size()>=32)return;
        auto name=row.substr(0,sep),key=row.substr(sep+1);
        if(name.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_")!=name.npos||
           key.empty()||key.size()>48||key.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789_.-")!=key.npos)return;
        for(auto& a:list)if(a.first==name)return;
        list.emplace_back(name,key);
    }
    controls.swap(list);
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
    if(state==1)item.last=job->result.body;
    job.reset();
}
void refresh(mis_call* call) noexcept {
    if(!live||GetCurrentThreadId()!=owner||!call||api->scope(call).kind!=4)return;
    try{
        auto channel=api->arg(call,"channel");
        if(!channel)return;
        auto found=posts.find(channel);
        if(found==posts.end())return; // no requests for unseen or undeclared content
        auto& item=found->second;
        receive(item);
        if(!item.pending)item.pending=request(found->first);
    }catch(...){}
}
}
// Private companion callbacks. Never retain a window or an engine pointer.
extern "C" __declspec(dllexport) const char* control_name(unsigned i) noexcept {
    return GetCurrentThreadId()==owner && i<controls.size()?controls[i].first.c_str():nullptr;
}
extern "C" __declspec(dllexport) const char* control_value(unsigned i) noexcept {
    if(!control_name(i)||!live)return nullptr;
    try{
        const auto& key=controls[i].second;
        auto [where,fresh]=posts.try_emplace(key);
        auto& item=where->second;
        if(fresh)item.pending=request(key);
        receive(item);
        return item.last.empty()?nullptr:item.last.c_str();
    }catch(...){}
    return nullptr;
}
extern "C" void mis_plugin(const mis_host* h){
    if(!h||h->abi!=MIS_ABI||!h->on_world||!h->read_file||!h->effect||!h->arg||!h->scope||owner)return;
    if(!h->read_file("mis/controls.txt",load,nullptr)||controls.empty())return;
    owner=GetCurrentThreadId();
    api=h;
    h->on_world(enter,leave);
    static constexpr mis_word word{"mis_refresh_text","country","channel:string","Refresh a visible local text channel."};
    h->effect(&word,refresh);
}
