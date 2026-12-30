// SPDX-License-Identifier: MIT
#define MIS_BUILD_PLUGIN
#include <mis/mis.h>
#include "wire.hpp"
#include "controls.hpp"
#include <fstream>
#include <bcrypt.h>
#include <map>
#include <charconv>
#include <optional>
#include <vector>

extern "C" __declspec(dllexport) const char* control_resource() noexcept { return "mis/controls.txt"; }

namespace {
using namespace mail;
using Task=std::shared_ptr<Job>;
using Controls=std::vector<std::pair<std::string,std::string>>;
using Audience=bool (*)(mis_ref) noexcept;
Audience local{};
using RequestLocal=void(*)(size_t,uint64_t) noexcept;
RequestLocal retry{};
uint64_t worldId{};
std::map<size_t,Controls> works;
const mis_host* api{};
struct Item {
    std::optional<size_t> work;
    std::vector<Task> waiting;
    std::string last, subscription;
    std::optional<mis_ref> audience;
    bool placeholder{};
    HANDLE changes=INVALID_HANDLE_VALUE;
    ~Item(){if(changes!=INVALID_HANDLE_VALUE)FindCloseChangeNotification(changes);}
};
std::map<std::string,Item,std::less<>> posts;
DWORD owner{};
bool live{};
uint64_t issued{};
bool load(size_t work,const void* data,size_t size){
    if(!data||!size)return false;
    Controls list;
    std::set<std::string_view> names;
    std::ofstream log;
    mis::posttext::parse_controls({static_cast<const char*>(data),size},names,
        [&](auto name,auto key){list.emplace_back(name,key);},
        [&](size_t line,const char* reason){
            if(!log.is_open()){
                auto root=game_root();
                if(root.empty())return;
                log.open(root/"mis.log",std::ios::app);
            }
            log<<"posttext work "<<work<<" mis/controls.txt line "<<line<<" skipped: "<<reason<<'\n';
        });
    return !list.empty() && works.try_emplace(work,std::move(list)).second;
}
void leave() noexcept {
    live=false;
    for(auto& item:posts)for(auto& task:item.second.waiting)cancel(*task);
    posts.clear();
}
void enter() noexcept {leave();issued=0;live=true;}
Task request(const std::string& key){
    unsigned char bytes[8];
    if(BCryptGenRandom(nullptr,bytes,sizeof bytes,BCRYPT_USE_SYSTEM_PREFERRED_RNG))return {};
    auto job=std::make_shared<Job>();
    job->channel=key;
    constexpr char digits[]="0123456789abcdef";
    for(auto v:bytes){
        job->request+=digits[v>>4];job->request+=digits[v&15];
    }
    // Keep the 32-hex wire ID. Order is assigned here, never by a worker.
    const auto order=++issued;
    for(int shift=60;shift>=0;shift-=4)job->request+=digits[(order>>shift)&15];
    auto arg=new Task(job);
    auto thread=reinterpret_cast<HANDLE>(_beginthreadex(nullptr,0,worker,arg,0,nullptr));
    if(!thread){delete arg;return {};}
    CloseHandle(thread);return job;
}
// Arm before publishing the request. A closed page needs no polling.
void start(Item& item,const std::string& key,bool explicit_request=false){
    if(explicit_request && retry && item.work)retry(*item.work,worldId);
    auto root=directory();
    if(root.empty())return;
    if(item.changes==INVALID_HANDLE_VALUE)
        item.changes=FindFirstChangeNotificationW(root.c_str(),FALSE,FILE_NOTIFY_CHANGE_FILE_NAME);
    auto task=request(key);
    if(!task)return;
    item.waiting.push_back(std::move(task));
}
void clear_text(Item& item){
    item.last.clear();
    item.placeholder=true;
}
// A scoped peer publishes the audience before the first reply and retires
// the route on reassignment. Other peers still use just .sent and .latest.
void receive(Item& item,const std::string& key){
    if(item.audience && !item.placeholder && !local(*item.audience)){
        // A page may switch back before the peer processes either change.
        // Forget the old nonce now so its .latest cannot restore that edition.
        clear_text(item);
        item.subscription.clear();
        item.audience.reset();
        for(auto& task:item.waiting)cancel(*task);
        item.waiting.clear();
        start(item,key);
        return;
    }
    if(item.subscription.empty() && item.waiting.empty())return;
    if(item.changes!=INVALID_HANDLE_VALUE){
        if(WaitForSingleObject(item.changes,0)==WAIT_TIMEOUT)return;
        if(!FindNextChangeNotification(item.changes)){
            FindCloseChangeNotification(item.changes);
            item.changes=INVALID_HANDLE_VALUE;
        }
    }
    auto root=directory();
    if(root.empty())return;
    bool retired=false;
    auto read=[&](const std::string& id,bool first){
        std::string body,tag;
        auto status=read_reply(root/(id+".latest"),id,key,body);
        if(first && status!=Status::valid)status=read_reply(root/(id+".sent"),id,key,body);
        auto path=root/(id+".audience");
        auto label=read_reply(path,id,key,tag);
        if(label==Status::valid && tag=="retired")return Status::retired;
        if(first && status!=Status::valid)return status;
        std::optional<mis_ref> scope;
        if(label==Status::valid){
            uint32_t country{};
            auto end=tag.data()+tag.size();
            auto parsed=std::from_chars(tag.data(),end,country);
            if(parsed.ec!=std::errc{} || parsed.ptr!=end)return Status::invalid;
            scope=mis_ref{4,country};
        }else if(label!=Status::missing || (!first && item.audience) ||
                 GetLastError()!=ERROR_FILE_NOT_FOUND){
            return Status::invalid;
        }
        if(scope && (!local(*scope) || (!first && item.placeholder))){
            if(first && item.audience && !item.placeholder && local(*item.audience))return Status::invalid;
            clear_text(item);
        }else if(status==Status::valid){
            item.last.swap(body);
            item.placeholder=false;
        }
        item.audience=scope;
        return Status::valid;
    };
    if(!item.subscription.empty() && read(item.subscription,false)!=Status::valid){
        clear_text(item);
        item.subscription.clear();
        item.audience.reset();
        retired=true;
    }
    // Try newest first. Once an edition wins, no older outstanding
    // reply can take its subscription back, even on a later frame.
    for(size_t n=item.waiting.size();n;--n){
        const auto& task=item.waiting[n-1];
        auto status=task->state.load(std::memory_order_acquire)==2
            ?Status::invalid:read(task->request,true);
        if(status==Status::missing)continue;
        if(status==Status::valid || status==Status::retired){
            // A retired refresh took over at the peer even if this page
            // never read its first reply. No older route can still be live.
            if(status==Status::retired){
                retired=true;
                item.subscription.clear();
                item.audience.reset();
            }else item.subscription=task->request;
            for(size_t i=0;i+1<n;++i)cancel(*item.waiting[i]);
            item.waiting.erase(item.waiting.begin(),item.waiting.begin()+n);
            break;
        }
        item.waiting.erase(item.waiting.begin()+(n-1));
    }
    if(retired && item.subscription.empty()){
        clear_text(item);
        start(item,key);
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
        receive(item,found->first);
        start(item,found->first,true);
    }catch(...){}
}
}
extern "C" __declspec(dllexport) void control_service(uint64_t id,RequestLocal request_local) noexcept {
    if(GetCurrentThreadId()!=owner||live)return;
    worldId=id;
    retry=request_local;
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
        if(fresh){
            item.work=work;
            start(item,key,true);
        }else if(item.work!=work){
            // A channel-only refresh cannot identify a work in this case.
            item.work.reset();
        }
        receive(item,key);
        if(item.placeholder)return "…";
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

// Borrow the current local inbox only during this game-thread callback.
extern "C" __declspec(dllexport) void control_inbox(mis_ref ref,
        void (*send)(const wchar_t*, void*), void* data) noexcept try {
    if(GetCurrentThreadId()!=owner || !live || !local || !local(ref) || !send)return;
    auto box=mail::directory();
    if(!box.empty())send(box.c_str(),data);
}catch(...){}
