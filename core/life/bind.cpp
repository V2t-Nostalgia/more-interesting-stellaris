// SPDX-License-Identifier: MPL-2.0
#include "borrow.h"
#include "../services.h"
#include <list>
namespace mis::life {
unsigned dispatch_depth() noexcept {return word_depth;}
namespace {
using Fn = void (*)();
using Tick = void (*)(void*);
struct Pair { Fn enter, exit; bool started=false; };
struct Item { Tick fn; void* data; };
struct Group {
    Entry key;
    std::list<Pair> pairs;
    std::list<Item> ticks;
    bool dead=false, page_closed=false;
#ifdef MIS_PAGE_START
    bool world_only=false;
#endif
};
std::list<Group> live, draft;
thread_local bool owner=false;
bool frozen=false, armed=false, frames=false, sealed=false, bad=false;
bool busy=false, closing=false, stopped=false, draining=false;
uint64_t world=0, latest=0, last=0;
Remove remove_source=nullptr;
Withdraw withdraw=nullptr;
bool returned=false;

void add(Fn a, Fn b) {
    if (!owner || draft.empty()) return;
    if (!a || !b) { bad=true; return; }
    auto& entries=draft.front().pairs;
    for (auto& p:entries) if (p.enter==a && p.exit==b) return;
    try { entries.push_back({a,b}); } catch (...) { bad=true; }
}
void tick(Tick fn, void* data) {
    if (!owner || draft.empty()) return;
    if (!fn) { bad=true; return; }
    auto& entries=draft.front().ticks;
    for (auto& t:entries) if (t.fn==fn && t.data==data) return;
    try { entries.push_back({fn,data}); } catch (...) { bad=true; }
}
void finish(Group& g) noexcept {
    for (auto it=g.pairs.rbegin();it!=g.pairs.rend();++it) {
        if (!it->started) continue;
        it->started=false;
        try { it->exit(); } catch (...) { g.dead=true; }
    }
}
// Never erase a group on its own callback stack. Cleanup can revoke another.
void sweep() noexcept {
    if (closing && world) { busy=false; return; }
    draining=true;
    for (;;) {
        auto it=live.begin();
        while (it!=live.end() && !it->dead) ++it;
        if (it==live.end()) break;
        finish(*it);
        live.erase(it);
    }
    draining=false;
    busy=false;
}
bool available() noexcept { return owner && sealed && !busy && !stopped; }
bool ready(uint64_t id) noexcept {
    if (services::closed() || !available() || world || id<=latest) return false;
    if (!planet::issuer.begin(id)) return false;
    world=latest=id;
    last=0;
    busy=true;
    for (auto& g:live)g.page_closed=false;
    for (auto& g:live) for (auto& p:g.pairs) {
        if (g.dead || closing) break;
        p.started=true;
        try { p.enter(); } catch (...) { g.dead=true; }
    }
    sweep();
    return true;
}
bool update(uint64_t id,uint64_t serial) noexcept {
    if (services::closed() || !available() || closing || !frames || !id || id!=world || serial<=last) return false;
    last=serial;
    busy=true;
    for (auto& g:live) for (auto& t:g.ticks) {
        if (g.dead || g.page_closed || closing) break;
        try { t.fn(t.data); } catch (...) { g.dead=true; }
    }
    sweep();
    return true;
}
bool loss(uint64_t id) noexcept {
    if (!owner || !sealed || stopped || !id || world!=id) return false;
    planet::issuer.revoke();
    closing=true; // irrevocable request, never use for cancel or closing a window
    if (busy || word_depth) return false;
    busy=true;
    if (!returned) returned=withdraw(id);
    if (!returned || planet::held) {
        busy=false;
        return false;
    }
    for (auto i=live.rbegin();i!=live.rend();++i) finish(*i);
    returned=false;
    world=0;
    sweep();
    closing=false;
    return true;
}
}
bool connect(Install worlds, Install full, Remove remove, Withdraw drop) noexcept {
    if (frozen || armed || stopped || !remove || !drop || (!!worlds==!!full)) return false;
    if (!(full?full:worlds)(ready,loss,full?update:nullptr)) return false;
    frames=full!=nullptr;
    remove_source=remove;
    withdraw=drop;
    owner=armed=true;
    return true;
}
void bind(mis_host& h) {
    frozen=true;
    if (!owner || stopped || sealed) return;
    h.on_world=add;
    if (frames) h.each_frame=tick;
}
bool stage(Entry entry) noexcept {
    if (!armed) return true;
    if (!owner || sealed || stopped || !draft.empty() || !entry) return false;
    bad=false;
    try { draft.push_back(Group{entry,{},{}}); } catch (...) { return false; }
    return true;
}
bool retiring() noexcept { return owner && closing; }
bool fenced() noexcept {
    return owner && (closing || stopped || (latest && !world));
}
Entry staged_entry() noexcept {
    return owner && !draft.empty() && !bad ? draft.front().key : nullptr;
}
bool staged_world() noexcept {
    return owner && !draft.empty() && !draft.front().pairs.empty();
}
bool valid() noexcept { return !armed || (owner && !draft.empty() && !bad); }
void commit(bool ok) noexcept {
    if (!owner || draft.empty()) return;
    if (ok && !bad && (!draft.front().pairs.empty() || !draft.front().ticks.empty()))
        live.splice(live.end(),draft);
    else draft.clear();
}
bool seal() noexcept {
    frozen=true;
    if (!owner || stopped || !draft.empty()) return false;
    sealed=true;
    return !live.empty();
}
#ifdef MIS_PAGE_START
// Retire this page without unregistering the admitted module for future worlds.
bool end_page(Entry key) noexcept {
    if(!key || !available() || !current() || word_depth || live.size()!=1)return false;
    auto& g=live.front();
    if(g.key!=key || g.dead || g.page_closed || g.pairs.size()!=1 || !g.pairs.front().started)return false;
    busy=true;
    g.page_closed=true;
    finish(g);
    const bool ok=!g.dead;
    sweep();
    return ok;
}
// Pin only explicitly verified, committed peers. Keep the count even if
// a peer is revoked: losing a participant must invalidate the page proof.
static size_t peers{};
bool pair_world_only(Entry entry) noexcept {
    if(!entry || !owner || sealed || busy || stopped || !draft.empty())return false;
    Group* match=nullptr;
    for(auto& g:live) if(g.key==entry){
        if(match || g.world_only || g.dead || !g.ticks.empty() || g.pairs.size()!=1)return false;
        match=&g;
    }
    if(!match)return false;
    match->world_only=true;
    ++peers;
    return true;
}
bool sole_page_group(Entry key) noexcept {
    if(!key || !available() || !current() || live.size()!=peers+1)return false;
    bool found=false;
    for(const auto& g:live){
        if(g.dead || g.page_closed || g.pairs.size()!=1 || !g.pairs.front().started)return false;
        if(g.key==key){
            if(found || g.world_only || g.ticks.size()!=1)return false;
            found=true;
        }else if(!g.world_only || !g.ticks.empty())return false;
    }
    return found;
}
#endif
bool revoke(Entry key) noexcept {
    if (!owner || !sealed || stopped || closing) return false;
    for (auto& g:live) if (g.key==key && !g.dead) {
        g.dead=true;
        if (!busy) { busy=true; sweep(); }
        return true;
    }
    return false;
}
uint64_t current() noexcept {
    return owner && !closing && !draining && !stopped ? world : 0;
}
bool publishable(uint64_t id) noexcept { return id && current()==id; }
bool shutdown() noexcept {
    if (!owner || busy || stopped || !draft.empty()) return false;
    if (world && !loss(world)) return false;
    stopped=true;
    remove_source();
    live.clear();
    return true;
}
bool stop_startup() noexcept {
    if (!armed) return true;
    return owner && !world && !busy && (stopped || shutdown());
}
}
