// SPDX-License-Identifier: MPL-2.0
#include "page_start.h"
#include "life/withdraw.h"
#include <map>
namespace mis::life { bool page_active(Entry) noexcept; bool end_page(Entry) noexcept; }
namespace mis::page_start {
namespace {
thread_local Sources source;
thread_local life::Edge up,down;
thread_local life::Frame pulse;
thread_local life::TextMedia pair;
struct Instance {
    page_fill::Binding lease;
    life::Entry consumer{};
    explicit Instance(page_fill::Inspect inspect):lease(inspect){}
};
thread_local std::map<uint64_t,Instance> pages;
thread_local uint64_t latest;
thread_local bool admitted,dispatching;
struct Dispatch {
    Dispatch(){dispatching=true;}
    ~Dispatch(){dispatching=false;}
};
auto selected() noexcept {
    page_fill::Proof p{};
    if(!admitted || !source.inspect(p))return pages.end();
    auto it=pages.find(p.occurrence);
    return it!=pages.end() && it->second.lease.matches(p)?it:pages.end();
}
bool open() noexcept try {
    if(!admitted || dispatching || life::word_depth || !life::current())return false;
    Dispatch guard;
#ifdef MIS_FILM_SOURCE
    if(media::film::blocked || !media::film::visible.empty())return false;
#endif
    page_fill::Proof p{};
    if(!source.inspect(p) || p.occurrence<=latest)return false;
    auto [it,added]=pages.try_emplace(p.occurrence,source.inspect);
    if(!added)return false;
    auto& lease=it->second.lease;
    text_source::PublicRoute route{};
    if(!lease.open() || !lease.matches(p) || !source.direct.authorize(route) ||
       !route.definition || route.epoch!=life::current() || !life::page_active(route.publisher) ||
       route.registration!=lease.receipt() ||
       text::publisher(route.function,route.registration)!=route.publisher || !lease.owns()){
        pages.erase(it);
        return false;
    }
    latest=p.occurrence;
    it->second.consumer=route.publisher;
    return true;
}catch(...){return false;}
bool fill(uint64_t n) noexcept {
    if(dispatching || life::word_depth)return false;
    Dispatch guard;
    auto page=selected();
    return page!=pages.end() && page->second.lease.before_fill(n,pulse);
}
bool close() noexcept {
    if(dispatching || life::word_depth)return false;
    Dispatch guard;
    auto it=selected();
    if(it==pages.end())return false;
    auto consumer=it->second.consumer;
    if(!life::page_active(consumer) || !it->second.lease.withdraw(media::invalidate))return false;
    pages.erase(it);
    if(source.retire_page)return source.retire_page(consumer);
    // A publisher without a per-page callback exits only with its last receiver.
    for(auto& [id,other]:pages)if(other.consumer==consumer)return true;
    return life::end_page(consumer);
}
bool begin(uint64_t id) noexcept {
    if(!admitted || !id || life::current() || life::retiring() || life::word_depth || !text::begin(id))return false;
    if(!pair.arm(id,[](uint64_t)noexcept{return text::end();},
#ifdef MIS_FILM_SOURCE
                       [](uint64_t w)noexcept{return source.movies ? media::film::before_loss(w) : media::invalidate();}
#else
                       [](uint64_t)noexcept{return media::invalidate();}
#endif
                       )){text::end();return false;}
#ifdef MIS_FILM_SOURCE
    if(source.movies) {
        if(media::film::capture_page_resources(source.resources,source.inventory) && up(id))return true;
    } else if(source.verify_pages()) {
        files::stop();
        if(media::film::capture_world(source.resources,source.inventory) && up(id))return true;
    }
#else
    if(up(id))return true;
#endif
    pair.drain(id);return false;
}
bool loss(uint64_t id) noexcept {
    if(!admitted || dispatching || !pages.empty() || !id || !down(id))return false;
    // Occurrence numbers may repeat only after the prior world fully drained.
    latest=0;
    return true;
}
bool attach(life::Edge a,life::Edge b,life::Frame f) noexcept {
    up=a;down=b;pulse=f;
    return a && b && f && source.install(begin,loss,open,fill,close);
}
void detach() noexcept {
    admitted=false;
    source.remove();
    pages.clear();latest=0;source={};
}
bool prepare() noexcept {
    if(!stage_native())return false;
    source=verified_sources();
#ifdef MIS_FILM_SOURCE
    if(!source.movies && (!source.pages || !source.verify_pages))return false;
    if(!source.movies && source.inventory!=media::film::Inventory::no_declarations)return false;
    if(!source.retire_page || !source.verify_film || !source.subscribe ||
       !source.resources.accept || source.resources.required.empty())return false;
#endif
    auto& d=source.direct;
    if(!source.permit || !source.inspect || !source.install || !source.remove ||
       !d.original || !d.accept || !d.inspect || !d.authorize || !d.assign || !d.snapshot || !d.open || !d.close)return false;
    return page_fill::prepare(source.permit) && life::connect(nullptr,attach,detach,
           [](uint64_t id)noexcept{return pair.drain(id);}) &&
           text::prepare(d,{},{}) && media::prepare(source.surface);
}
}
bool owns() noexcept {
    auto page=selected();
    return page!=pages.end() && page->second.consumer && page->second.lease.owns();
}
}
