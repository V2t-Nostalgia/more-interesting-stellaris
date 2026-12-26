// SPDX-License-Identifier: MPL-2.0
// Private integration, same verified owner and dispatch thread.
#include "life/withdraw.h"
#include "views.h"
namespace mis::planet_start {

namespace {
thread_local life::TextMedia pair;
thread_local bool objects_live{};
bool open_views() noexcept {
    const auto v=verified_views();
    return v.direct.accept && v.direct.original &&
           text::prepare(v.direct,{},{}) && media::prepare(v.surface);
}
bool end_text(uint64_t) noexcept { return text::end(); }
bool end_media(uint64_t) noexcept { return media::invalidate(); }
bool withdraw(uint64_t id) noexcept {
    if(objects_live){
        refs::revoke();
        objects_live=false;
    }
    return pair.drain(id);
}
}
}
