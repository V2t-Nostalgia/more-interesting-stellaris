// SPDX-License-Identifier: MIT
#define MIS_BUILD_PLUGIN
#include "port.h"
#include <charconv>
#include <chrono>
#include <cstring>

namespace {
using Clock = std::chrono::steady_clock;
const mis_host* host;
bool live;
struct Shot {
    mis_ref planet{};
    int distance{}, seconds{};
    bool playing{}, cancel{};
    Clock::time_point start{};
} shot;

bool number(mis_call* call, const char* field, int low, int high, int& value) {
    auto p = host->arg(call, field);
    if (!p || !*p) return false;
    auto end = p + std::strlen(p);
    auto result = std::from_chars(p, end, value);
    return result.ec == std::errc{} && result.ptr == end && value >= low && value <= high;
}

void push(mis_call* call) {
    Shot next{};
    next.planet = host->scope(call);
    if (!live || shot.planet.kind || next.planet.kind != 2 || next.planet.id == UINT32_MAX) return;
    if (!number(call, "distance", 60, 400, next.distance) ||
        !number(call, "seconds", 1, 30, next.seconds)) {
        host->log(call, "mis_camera_push requires distance 60..400 and seconds 1..30 (integers)");
        return;
    }
    shot = next;
}
void stop(mis_call* call) {
    auto p = host->scope(call);
    if (live && p.kind == 2 && shot.planet.kind == 2 && p.id == shot.planet.id)
        shot.cancel = true;
}
void release() {
    if (shot.playing) camera::finish();
    shot = {};
}
void frame(void*) {
    if (!live || !shot.planet.kind) return;
    if (shot.cancel) return release();
    if (!shot.playing) {
        if (!camera::begin(shot.planet)) return release();
        shot.playing = true;
        shot.start = Clock::now();
    }
    const double t = std::chrono::duration<double>(Clock::now() - shot.start).count() / shot.seconds;
    if (t >= 1) return release();
    const double u = t * t * (3 - 2 * t);
    if (!camera::pose(static_cast<float>(shot.distance * (2 - u)))) release();
}
void enter() { live = true; }
void leave() {
    live = false;
    camera::discard();
    shot = {};
}
}
extern "C" void mis_plugin(const mis_host* h) {
    if (!h || h->abi != MIS_ABI || !h->effect || !h->scope || !h->arg ||
        !h->log || !h->on_world || !h->each_frame || host) return;
    host = h;
    static const mis_word move{"mis_camera_push", "planet", "distance:int seconds:int",
                               "Local camera push and automatic restore."};
    static const mis_word cancel{"mis_camera_stop", "planet", "",
                                 "Local stop and restore for this planet."};
    h->on_world(enter, leave);
    h->each_frame(frame, nullptr);
    h->effect(&move, push);
    h->effect(&cancel, stop);
}
