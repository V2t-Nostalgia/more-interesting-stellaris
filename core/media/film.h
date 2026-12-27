// SPDX-License-Identifier: MIT
#pragma once
#include "provider.h"
#include "../words.h"
#include "../life/bind.h"
#include "../files/view.h"
#include "../services.h"
#include <string>
#include <algorithm>
#include <vector>

// Internal only. All calls on the verified presentation owner.
// Source calls filled after native Init/fill and leaving BEFORE hide,
// rebind or destruction. occurrence is a monotonic fill identity, never
// an event number or an address. Repeated fills retain the same identity.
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
inline bool capture_world(files::Reader r,Inventory mode) noexcept {
    if(mode==Inventory::no_declarations)
        return r.accept && !r.required.empty() && files::capture(r,{});
    constexpr std::string_view dirs[]{"mis/event_media","mis/event_videos"};
    return files::capture(r,dirs);
}
inline life::Install register_edges{};
inline life::Edge ready{};
inline Check check{};
inline DWORD owner{};
inline std::string key;
inline uint64_t world{},highest{},serial{};
inline std::vector<uint64_t> visible;
inline bool blocked{};
inline bool here() noexcept {return owner==GetCurrentThreadId() && !services::closed();}
inline bool drain() noexcept {
    if(owner!=GetCurrentThreadId())return false;
    blocked=true;
    if(deliver && !deliver(nullptr,0,0))return false;
    if(!invalidate())return false;
    visible.clear();world=0;key.clear();blocked=false;
    return true;
}
inline bool before_loss(uint64_t id) noexcept {
    return (!world || world==id) && drain();
}
inline bool render() noexcept {
    if(!here() || blocked)return false;
    if(visible.empty())return true;
    if(!life::publishable(world) || !deliver || !check)return drain();
    float gain=0;
    for(auto id:visible){
        float g=-1;
        if(!check(world,id,key.c_str(),g) || !(g>=0 && g<=1) ||
           (id!=visible.front() && g!=gain))return drain();
        gain=g;
    }
    return deliver(key.c_str(),serial,gain) || drain();
}
inline bool leaving(uint64_t w,uint64_t occurrence) noexcept {
    if(!here() || blocked)return false;
    if(world!=w)return true;
    auto p=std::find(visible.begin(),visible.end(),occurrence);
    if(p==visible.end())return true;
    if(visible.size()==1)return drain();
    visible.erase(p);
    return true;
}
inline bool filled(uint64_t w,uint64_t occurrence,const char* sprite) noexcept {
    if(!here() || blocked || !life::publishable(w) || !occurrence || !sprite || !*sprite)return false;
    if(std::find(visible.begin(),visible.end(),occurrence)!=visible.end())
        return key==sprite ? render() : drain();
    if(occurrence<=highest || serial==UINT64_MAX)return false;
    highest=occurrence;
    if(!visible.empty() && key!=sprite)return false; // existing group has one live surface
    try {
        if(visible.empty()){key=sprite;world=w;++serial;}
        visible.push_back(occurrence);
        return render();
    }catch(...){return drain();}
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
                    Inventory mode=Inventory::scan) noexcept {
    if(mode==Inventory::no_declarations && (!reader.accept || reader.required.empty()))return false;
    if(owner || !checked || !install || !remove || !files::defer_capture() || !prepare(provider))return false;
    mounted=reader;
    inventory=mode;
    register_edges=install;
    owner=GetCurrentThreadId();
    check=checked;
    return life::connect(subscribe,nullptr,remove,before_loss);
}
inline bool bind_plugin(HMODULE module) noexcept {
    if(!here() || !module || deliver)return false;
    deliver=reinterpret_cast<Frame>(GetProcAddress(module,"mis_film_frame"));
    match=reinterpret_cast<Match>(GetProcAddress(module,"mis_film_match"));
    return deliver && match;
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
};
std::span<const Publisher> verified_publishers() noexcept;
// Defined by trusted build-specific delivery. No permissive fallback.
bool attach() noexcept;
bool verified_connect() noexcept;
}
