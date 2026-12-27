// SPDX-License-Identifier: MPL-2.0
#include "bind.h"
#include <cmath>
#include <limits>

namespace mis::refs {
namespace {
thread_local uint64_t world{};
thread_local Service service{};
thread_local Callback* top{};
thread_local bool active{}, stopped{}, busy{};
struct Reading {
    Reading() { busy = true; }
    ~Reading() { busy = false; }
};
int alive(mis_ref src) noexcept { return usable(src, src.kind); }

double var(mis_ref src, const char* name) noexcept {
    return lookup(src, name).value_or(std::numeric_limits<double>::quiet_NaN());
}
}

bool prepare(Service s) noexcept {
    if (stopped || top || service.live || !s.live) return false;
    service = s;
    return true;
}
void bind(mis_host& h) {
    if (h.abi != MIS_ABI || !service.live || h.alive || h.var) return;
    h.alive = alive;
    if (service.number) h.var = var;
}
void revoke() noexcept { active = false; }
bool begin_world(uint64_t serial) noexcept {
    if (!service.live || top || active || serial <= world) return false;
    world = serial;
    active = true;
    return true;
}
void stop() noexcept {
    revoke();
    stopped = true;
    service = {};
}

Callback::Callback() noexcept : previous_(top) { top = this; }
Callback::~Callback() { top = previous_; }
Callback::Callback(mis_call& call, mis_ref src, uint64_t mask,
                   std::span<const std::string_view> keys) noexcept : Callback() {
    if (!active || busy || (src.kind != 2 && src.kind != 4 && src.kind != 8 && src.kind != 64) ||
        src.id == UINT32_MAX || !(mask & src.kind) || (mask & ~uint64_t{2 | 4 | 8 | 64})) return;
    call_ = &call;
    src_ = src;
    keys_ = keys;
}

bool script_alive(mis_ref src, uint64_t serial) noexcept {
    return serial == world && usable(src, src.kind);
}

bool usable(mis_ref src, uint32_t expected) noexcept {
    if (!active || busy || !top || !top->call_ || expected != src.kind ||
        src.kind != top->src_.kind || src.id != top->src_.id) return false;
    Reading guard;
    return service.live(*top->call_, src) && active;
}

std::optional<double> lookup(mis_ref src, const char* name) noexcept {
    if (!name || !active || busy || !top || !service.number) return {};
    for (auto key : top->keys_) {
        // Pass only trusted, immutable declaration bytes to the provider.
        if (key.empty() || key.find('\0') != key.npos) continue;
        size_t i = 0;
        while (i < key.size() && name[i] == key[i]) ++i;
        if (i != key.size() || name[i] != '\0') continue;
        if (!usable(src, src.kind)) return {};
        Reading guard;
        auto result = service.number(*top->call_, src, key);
        if (active && result && std::isfinite(*result)) return result;
        return {};
    }
    return {};
}
bool idle_for_stop() noexcept { return !top && !busy; }
}
