// SPDX-License-Identifier: MIT
#pragma once
#include "provider.h"
#include "../words.h"
#include "../life/bind.h"
#include "../files/view.h"
#include "../files/range.h"
#include "../services.h"
#include <string>
#include <algorithm>
#include <vector>

// Internal only. All calls on the verified presentation owner.
// Source calls filled after native Init/fill and leaving BEFORE hide,
// rebind or destruction. occurrence is a monotonic fill identity, never
// an event number or an address. Repeated fills retain the same identity.
namespace mis::media {bool withdraw_film(std::string_view) noexcept;}
namespace mis::media::film {
using Frame=bool (*)(const char*,uint64_t,float) noexcept;
using Check=bool (*)(uint64_t world,uint64_t occurrence,const char* key,float& gain) noexcept;
using Lookup=const void* (*)(const char*) noexcept;
using Match=const char* (*)(const void*,Lookup) noexcept;
inline Match match{};
inline Frame deliver{};
inline files::Reader mounted{};
// Only the trusted delivery can attest that its complete reviewed inventory
// has no movie declarations. Never infer this from failed mounted reads.
enum class Inventory { scan, no_declarations };
inline Inventory inventory{Inventory::scan};
inline std::vector<std::string_view> directories;
inline bool capture_world(files::Reader r,Inventory mode) noexcept {
    if(mode==Inventory::no_declarations)
        return r.accept && !r.required.empty() && files::capture(r,{});
    return !directories.empty() && files::capture(r,directories);
}
inline life::Install register_edges{};
inline life::Edge ready{};
inline Check check{};
inline DWORD owner{};
struct Group {
    std::string sprite;
    uint64_t serial;
    std::vector<uint64_t> members;
};
inline std::string_view key; // borrowed only during dispatch
inline uint64_t world{},highest{},serial{};
inline std::vector<Group> visible;
inline bool blocked{};
inline bool here() noexcept {return owner==GetCurrentThreadId() && !services::closed();}
inline bool drain() noexcept {
    if(owner!=GetCurrentThreadId())return false;
    blocked=true;
    if(deliver && !deliver(nullptr,0,0))return false;
    if(!invalidate())return false;
    visible.clear();world=0;key={};blocked=false;
    return true;
}
inline bool before_loss(uint64_t id) noexcept {
    return (!world || world==id) && drain();
}
inline bool send(const Group& group,float gain) noexcept {
    key=group.sprite;
    bool ok=deliver(gain<0 ? nullptr : group.sprite.c_str(),group.serial,gain);
    if(ok && gain<0)ok=withdraw_film(key);
    key={};
    return ok;
}
inline bool render() noexcept {
    if(!here() || blocked)return false;
    if(visible.empty())return true;
    if(!life::publishable(world) || !deliver || !check)return drain();
    for(auto it=visible.begin();it!=visible.end();){
        float gain=-1;
        for(auto id:it->members){
            float g=-1;
            if(!check(world,id,it->sprite.c_str(),g) || !(g>=0 && g<=1) ||
               (gain>=0 && gain!=g)){gain=-1;break;}
            gain=g;
        }
        if(!send(*it,gain))return drain();
        if(gain<0)it=visible.erase(it);
        else ++it;
    }
    if(visible.empty())world=0;
    return true;
}
inline bool leaving(uint64_t w,uint64_t occurrence) noexcept {
    if(!here() || blocked)return false;
    if(world!=w)return true;
    for(auto it=visible.begin();it!=visible.end();++it){
        auto& ids=it->members;
        auto pos=std::find(ids.begin(),ids.end(),occurrence);
        if(pos==ids.end())continue;
        if(ids.size()>1){ids.erase(pos);return true;}
        if(!deliver || !send(*it,-1))return false;
        visible.erase(it);
        if(visible.empty())world=0;
        return true;
    }
    return true;
}
inline bool filled(uint64_t w,uint64_t occurrence,const char* sprite) noexcept {
    if(!here() || blocked || !life::publishable(w) || !occurrence || !sprite || !*sprite ||
       (world && world!=w))return false;
    Group* same=nullptr;
    for(auto& group:visible){
        auto& ids=group.members;
        if(std::find(ids.begin(),ids.end(),occurrence)!=ids.end())
            return group.sprite==sprite ? render() : leaving(w,occurrence);
        if(group.sprite==sprite)same=&group;
    }
    if(occurrence<=highest || serial==UINT64_MAX)return false;
    try {
        if(same)same->members.push_back(occurrence);
        else visible.push_back({sprite,++serial,{occurrence}});
        highest=occurrence;
        world=w;
        return render();
    }catch(...){return false;}
}
// Called only while the registered native picture and definition are pinned.
inline bool update(uint64_t w,uint64_t occurrence,const void* definition,Lookup lookup) noexcept {
    if(!here() || blocked || !life::publishable(w) || !match)return false;
    const char* name=definition && lookup ? match(definition,lookup) : nullptr;
    if(!name)return leaving(w,occurrence);
    return filled(w,occurrence,name);
}
inline bool entered(uint64_t id) noexcept {
    if(!here() || !id || life::current() || life::retiring())return false;
    // Startup precedes Mod mounting. A missing view leaves the native image alone.
    files::stop();
    if(!capture_world(mounted,inventory)){
        diagnostic("film resource capture failed");
        if(!mounted.required.empty())return false;
    }
    return ready(id);
}
inline bool subscribe(life::Edge enter,life::Edge leave,life::Frame tick) noexcept {
    if(tick || !enter || !leave)return false;
    ready=enter;
    return register_edges(entered,leave,nullptr);
}
inline bool connect(files::Reader reader,Provider provider,Check checked,
                    life::Install install,life::Remove remove,
                    Inventory mode=Inventory::scan,bool shared=false) noexcept {
    if(mode==Inventory::no_declarations && (!reader.accept || reader.required.empty()))return false;
    if(owner || !checked || !install || !remove || !files::defer_capture() || !prepare(provider))return false;
    mounted=reader;
    inventory=mode;
    register_edges=install;
    owner=GetCurrentThreadId();
    check=checked;
    return shared || life::connect(subscribe,nullptr,remove,before_loss);
}
inline bool bind_plugin(HMODULE module) noexcept {
    if(!here() || !module || deliver)return false;
    deliver=reinterpret_cast<Frame>(GetProcAddress(module,"mis_film_frame"));
    match=reinterpret_cast<Match>(GetProcAddress(module,"mis_film_match"));
    using BindReader=void (*)(files::OpenRange) noexcept;
    auto bindReader=reinterpret_cast<BindReader>(GetProcAddress(module,"mis_film_reader"));
    if(bindReader)bindReader(files::open_range);
    return deliver && match && bindReader;
}
#ifdef MIS_PAGE_START
// Combined delivery verifies the module and revalidates the mounted view
// including the preloaded declaration before entering a world.
inline bool capture_page_resources(files::Reader r,Inventory mode=Inventory::scan) noexcept {
    if(!here() || blocked || !visible.empty() || !r.accept || r.required.empty())return false;
    files::stop();
    return capture_world(r,mode);
}
// Use only after the shared page delivery prepared the surface and file view.
// The same checked owner calls update and leaving, never two subscriptions.
inline bool join_page(HMODULE module, life::Entry entry, Check checked) noexcept {
    if(!module || !entry || !checked || owner || deliver || match ||
       GetProcAddress(module,"mis_plugin")!=reinterpret_cast<FARPROC>(entry))return false;
    owner=GetCurrentThreadId();
    if(!bind_plugin(module) || !life::pair_world_only(entry)){
        owner=0; deliver=nullptr; match=nullptr; return false;
    }
    check=checked;
    return true;
}
#endif
// Immutable selected rows from the verified delivery, in load order.
// approve checks the exact installed image before loading. bind runs only
// after a committed batch, on the owning thread. No plugin supplies rows.
struct Publisher {
    std::wstring_view file;
    bool (*approve)(const wchar_t* path) noexcept;
    bool companion{};
    bool (*bind)(HMODULE,life::Entry) noexcept{};
    std::span<const Expected> declarations{};
};
std::span<const Publisher> verified_publishers() noexcept;
// Defined by trusted build-specific delivery. No permissive fallback.
bool attach() noexcept;
bool verified_connect() noexcept;
}
