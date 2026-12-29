// SPDX-License-Identifier: MIT
#include "spatial_provider.h"
#include "shared_view.h"
namespace camera::spatial::native {
using provider::source;
namespace {
bool finite(Point p) noexcept {
    return std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z);
}
bool valid(const Pose& p) noexcept {
    return finite(p.centre) && p.distance > 0 && std::isfinite(p.distance)
        && std::isfinite(p.pitch) && std::isfinite(p.yaw);
}
bool accept(Subject s, Subject& out) noexcept {
    Point p{};
    if (!resolve(nullptr,s,p)) return false;
    out = s;
    return true;
}
}
const char* request(mis_call* call, uint32_t& audience) noexcept {
    return provider::request(call, audience);
}
bool local(uint32_t audience) noexcept { return provider::local(audience); }
bool selected(Subject& out) noexcept {
    Subject s{};
    return source().current() && source().selection(s) && accept(s,out);
}
bool from_scope(mis_ref r,Subject& out) noexcept {
    Subject s{};
    return source().current() && source().scope(r,s) && accept(s,out);
}
bool resolve(void*,Subject s,Point& out) noexcept {
    Point p{};
    if (!s.kind || !source().current() || !source().visible_position(s,p) || !finite(p)) return false;
    out = p;
    return true;
}
bool acquire(Pose& out) noexcept {
    return source().current() && viewer().begin_film([&](Pose& saved) {
        if (!source().begin(saved)) return false;
        if (!valid(saved)) { source().finish(); return false; }
        out=saved;
        return true;
    });
}
bool apply(const Pose& p) noexcept {
    return valid(p) && source().current() &&
        viewer().film([&](Pose&) { return source().write(p); });
}
void release() noexcept {
    if (!source().current()) { discard(); return; }
    viewer().finish_film([](Pose&) { source().finish(); return true; });
}
void discard() noexcept {
    if (viewer().filming()) { viewer().discard_film(); source().forget(); }
}
}
