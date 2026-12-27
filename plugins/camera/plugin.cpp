// SPDX-License-Identifier: MIT
#define MIS_BUILD_PLUGIN
#include "port.h"
#include "arc.h"
#include <charconv>
#include <chrono>
#include <cstring>

namespace {
using Clock = std::chrono::steady_clock;
const mis_host* host;
bool live;
struct Push { int distance{}, seconds{}; };
struct Shot {
    mis_ref planet{};
    Push first{}, second{};
    bool playing{}, cancel{}, stern{};
    bool continuous{};
    camera::Arc arc{};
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
    const auto p = host->scope(call);
    if (!live || shot.cancel || p.kind != 2 || p.id == UINT32_MAX) return;
    const char* flag = host->arg(call, "queue");
    const bool append = flag && !std::strcmp(flag, "yes");
    if (flag && !append && std::strcmp(flag, "no")) {
        host->log(call, "mis_camera_push queue must be yes or no");
        return;
    }
    if (append) {
        if (!shot.planet.kind || shot.planet.id != p.id || shot.second.seconds) return;
    } else if (shot.planet.kind) return;
    Push next{};
    if (!number(call, "distance", 60, 400, next.distance) ||
        !number(call, "seconds", 1, 30, next.seconds)) {
        host->log(call, "mis_camera_push requires distance 60..400 and seconds 1..30 (integers)");
        return;
    }
    if (append) shot.second = next;
    else {
        shot.planet = p;
        shot.first = next;
    }
}
void stern(mis_call* call) {
    auto p = host->scope(call);
    if (!live || shot.playing || shot.cancel || shot.second.seconds ||
        p.kind != 2 || !shot.planet.kind || shot.planet.id != p.id) return;
    Push next{};
    if (!number(call, "distance", 60, 12600, next.distance) ||
        !number(call, "seconds", 1, 30, next.seconds)) {
        shot = {};
        return;
    }
    shot.second = next;
    shot.stern = true;
    const char* mode = host->arg(call, "transition");
    if (mode && std::strcmp(mode, "cut")) {
        if (std::strcmp(mode, "arc")) {
            host->log(call, "mis_camera_stern transition must be cut or arc");
            shot = {};
            return;
        }
        shot.continuous = true;
    }
}
void stop(mis_call* call) {
    auto p = host->scope(call);
    if (live && p.kind == 2 && shot.planet.kind == 2 && p.id == shot.planet.id) {
        shot.second = {};
        shot.cancel = true;
    }
}
void release() {
    if (shot.playing) camera::finish();
    shot = {};
}
void frame(void*) {
    if (!live || !shot.planet.kind) return;
    if (shot.cancel) return release();
    if (!shot.playing) {
        if (shot.stern && !camera::cast()) return release();
        if (!camera::begin(shot.planet)) return release();
        shot.playing = true;
        shot.start = Clock::now();
    }
    // Both segments share the original view and one continuous clock.
    const double elapsed = std::chrono::duration<double>(Clock::now() - shot.start).count();
    if (elapsed >= shot.first.seconds + shot.second.seconds) return release();
    if (shot.continuous) {
        camera::Scene scene{};
        camera::Pose pose{};
        if (!camera::sample(scene) ||
            !shot.arc.evaluate(scene, static_cast<float>(elapsed / shot.first.seconds),
                               static_cast<float>(shot.first.distance),
                               static_cast<float>(shot.second.distance), pose) ||
            !camera::compose(pose)) release();
        return;
    }
    const bool second = elapsed >= shot.first.seconds;
    const auto& segment = second ? shot.second : shot.first;
    if (second && shot.stern) {
        if (!camera::track(static_cast<float>(segment.distance))) release();
        return;
    }
    const double t = (elapsed - (second ? shot.first.seconds : 0)) / segment.seconds;
    const double u = t * t * (3 - 2 * t);
    if (!camera::pose(static_cast<float>(segment.distance * (2 - u)))) release();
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
                               "Local camera push, optional queue = yes for one follow-up, then restore."};
    static const mis_word cancel{"mis_camera_stop", "planet", "",
                                 "Local stop and restore for this planet."};
    h->on_world(enter, leave);
    h->each_frame(frame, nullptr);
    h->effect(&move, push);
    static const mis_word tail{"mis_camera_stern", "planet", "distance:int seconds:int",
                               "Append the locally focused single ship to this planet push."};
    h->effect(&tail, stern);
    h->effect(&cancel, stop);
}
