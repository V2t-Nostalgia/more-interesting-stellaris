// SPDX-License-Identifier: MPL-2.0
#include "page_start.h"
#include "life/withdraw.h"
#include <optional>
namespace mis::life { bool sole_page_group(Entry) noexcept; bool end_page(Entry) noexcept; }
namespace mis::page_start {
namespace {
thread_local Sources source;
thread_local life::Edge up,down;
thread_local life::Frame pulse;
thread_local life::TextMedia pair;
thread_local std::optional<page_fill::Binding> lease;
thread_local bool admitted,opened,spent;
thread_local life::Entry consumer;
bool open() noexcept {
    if (!admitted || !lease || opened || spent || life::word_depth || !life::current()) return false;
#ifdef MIS_FILM_SOURCE
    if(media::film::blocked || !media::film::visible.empty())return false;
#endif
    text_source::PublicRoute route{};
    if (!lease->open())return false;
    opened=true;
    if(!source.direct.authorize(route) || !route.definition || route.epoch!=life::current() ||
       !life::sole_page_group(route.publisher) || route.registration!=lease->receipt() ||
       text::publisher(route.function,route.registration)!=route.publisher || !lease->owns()){
        opened=false;spent=true;return false;
    }
    consumer=route.publisher;
    return true;
}
bool fill(uint64_t n) noexcept {
    return admitted && opened && !life::word_depth && lease->before_fill(n,pulse);
}
bool close() noexcept {
    if(!admitted || !opened || life::word_depth || !lease->withdraw(media::invalidate))return false;
    spent=true;opened=false;
    if(!source.retire_page)return life::end_page(consumer);
    if(!life::sole_page_group(consumer) || !source.retire_page(consumer))return false;
    // Keep the binding's occurrence watermark and the world's frame sequence.
    consumer=nullptr;spent=false;
    return true;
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
    if(!admitted || opened || !id || !down(id))return false;
    // Occurrence numbers may repeat only after the prior world fully drained.
    lease.emplace(source.inspect);
    consumer=nullptr;spent=false;
    return true;
}
bool attach(life::Edge a,life::Edge b,life::Frame f) noexcept {
    up=a;down=b;pulse=f;
    return a && b && f && source.install(begin,loss,open,fill,close);
}
void detach() noexcept {
    admitted=false;
    source.remove();
    lease.reset();source={};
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
    lease.emplace(source.inspect);
    return page_fill::prepare(source.permit) && life::connect(nullptr,attach,detach,
           [](uint64_t id)noexcept{return pair.drain(id);}) &&
           text::prepare(d,{},{}) && media::prepare(source.surface);
}
}
bool owns() noexcept {return admitted && opened && lease && lease->owns();}
}
