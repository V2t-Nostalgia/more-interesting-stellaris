// SPDX-License-Identifier: MIT
// Build as a separate executable with the SDK include path.
#include "plugin.cpp"
#include <cassert>
struct mis_call { mis_ref ref; const char* dist; const char* seconds; const char* queue{}; };
int begins, writes, restores, lost, errors;
bool reject;
float zoom;
namespace camera {
bool begin(mis_ref p) noexcept { ++begins; return !reject && p.kind == 2; }
bool pose(float d) noexcept { ++writes; zoom = d; return d >= 60 && d <= 800; }
bool finish() noexcept { ++restores; return true; }
void discard() noexcept { ++lost; }
}
int main() {
    mis_host h{};
    h.abi = MIS_ABI;
    static void (*start)(mis_call*), (*cancel)(mis_call*);
    static void (*tick)(void*);
    static void (*open)(), (*close_world)();
    h.effect = [](const mis_word* w, void (*fn)(mis_call*)) {
        assert(!std::strcmp(w->scopes, "planet"));
        if (!std::strcmp(w->name, "mis_camera_push")) start = fn;
        if (!std::strcmp(w->name, "mis_camera_stop")) cancel = fn;
    };
    h.scope = [](mis_call* c) { return c->ref; };
    h.arg = [](mis_call* c, const char* key) {
        if (!std::strcmp(key, "queue")) return c->queue;
        return !std::strcmp(key, "distance") ? c->dist : c->seconds;
    };
    h.log = [](mis_call*, const char*) { ++errors; };
    h.on_world = [](void (*a)(), void (*b)()) { open = a; close_world = b; };
    mis_plugin(&h);
    assert(!start);
    h.each_frame = [](void (*fn)(void*), void*) { tick = fn; };
    mis_plugin(&h);
    assert(start && cancel && tick && open && close_world);
    mis_call a{{2, 0}, "92", "6"}, b{{2, 3}, "180", "10"};
    start(&a);
    open();
    for (auto c : {mis_call{{4, 0}, "92","6"}, mis_call{{2,1},nullptr,"6"},
                   mis_call{{2,1},"92x","6"}, mis_call{{2,1},"92","31"}}) start(&c);
    tick(nullptr);
    assert(!begins && errors == 3);
    start(&b); cancel(&b); tick(nullptr);
    assert(!begins);
    reject = true;
    start(&a); tick(nullptr);
    reject = false;
    start(&a); start(&b); tick(nullptr); cancel(&b); tick(nullptr);
    assert(begins == 2 && writes == 2 && !restores);
    cancel(&a); tick(nullptr); tick(nullptr);
    assert(restores == 1 && writes == 2);
    start(&a); tick(nullptr);
    shot.start -= std::chrono::seconds(6);
    tick(nullptr);
    assert(restores == 2);
    start(&a); tick(nullptr); close_world(); open(); tick(nullptr);
    assert(lost == 1 && writes == 4 && restores == 2);

    mis_call wide{{2, 0}, "180", "3"}, near{{2, 0}, "92", "6", "yes"};
    mis_call other{{2, 3}, "100", "5", "yes"}, third{{2, 0}, "200", "3", "yes"};
    start(&near); tick(nullptr);
    assert(!shot.playing);
    start(&wide); start(&a); start(&other); start(&near); start(&third);
    tick(nullptr);
    assert(zoom > 359 && begins == 5);
    shot.start -= std::chrono::seconds(3);
    tick(nullptr);
    assert(zoom > 183 && zoom <= 184 && restores == 2 && begins == 5);
    start(&third);
    shot.start -= std::chrono::seconds(3);
    tick(nullptr);
    assert(zoom > 137 && zoom <= 138 && restores == 2);
    shot.start -= std::chrono::seconds(3);
    tick(nullptr); tick(nullptr);
    assert(restores == 3 && begins == 5);

    start(&wide); start(&near); tick(nullptr); cancel(&wide); start(&near);
    tick(nullptr); tick(nullptr);
    assert(restores == 4 && !shot.second.seconds && begins == 6);
    start(&wide); start(&near); tick(nullptr);
    shot.start -= std::chrono::seconds(12);
    tick(nullptr);
    assert(begins == 7 && restores == 5);
    start(&wide); start(&near); cancel(&wide); tick(nullptr);
    assert(begins == 7 && restores == 5);
    start(&wide); start(&near); tick(nullptr);
    shot.start -= std::chrono::seconds(4);
    tick(nullptr); cancel(&near); tick(nullptr);
    assert(begins == 8 && restores == 6 && !shot.planet.kind);
}
