// SPDX-License-Identifier: MIT
// Build as a separate executable with the SDK include path.
#include "plugin.cpp"
#include "follow.h"
#include <cassert>
#include <string>
struct mis_call { mis_ref ref; const char* dist; const char* seconds; const char* queue{}; const char* transition{}; };
int begins, writes, restores, lost, errors;
bool reject;
float zoom;
std::string calls;
bool can_cast = true, can_track = true;
namespace camera {
bool begin(mis_ref p) noexcept { calls += 'B'; ++begins; return !reject && p.kind == 2; }
bool pose(float d) noexcept { calls += 'P'; ++writes; zoom = d; return d >= 60 && d <= 800; }
bool finish() noexcept { calls += 'F'; ++restores; return true; }
void discard() noexcept { calls += 'D'; ++lost; }
Pose output;
bool sample(Scene& s) noexcept {
    calls += 'S';
    s = {{0,-150,200}, {0,6,0}, -.8f,.6f};
    return true;
}
bool compose(const Pose& p) noexcept { calls += 'A'; output=p; return true; }
bool cast() noexcept { calls += 'C'; return can_cast; }
bool track(float distance) noexcept {
    assert(distance == 125.f);
    calls += 'T';
    return can_track;
}
}
int main() {
    mis_host h{};
    h.abi = MIS_ABI;
    static void (*start)(mis_call*), (*append_stern)(mis_call*), (*cancel)(mis_call*);
    static void (*tick)(void*);
    static void (*open)(), (*close_world)();
    h.effect = [](const mis_word* w, void (*fn)(mis_call*)) {
        assert(!std::strcmp(w->scopes, "planet"));
        if (!std::strcmp(w->name, "mis_camera_push")) start = fn;
        if (!std::strcmp(w->name, "mis_camera_stern")) append_stern = fn;
        if (!std::strcmp(w->name, "mis_camera_stop")) cancel = fn;
    };
    h.scope = [](mis_call* c) { return c->ref; };
    h.arg = [](mis_call* c, const char* key) {
        if (!std::strcmp(key, "transition")) return c->transition;
        if (!std::strcmp(key, "queue")) return c->queue;
        return !std::strcmp(key, "distance") ? c->dist : c->seconds;
    };
    h.log = [](mis_call*, const char*) { ++errors; };
    h.on_world = [](void (*a)(), void (*b)()) { open = a; close_world = b; };
    mis_plugin(&h);
    assert(!start);
    h.each_frame = [](void (*fn)(void*), void*) { tick = fn; };
    mis_plugin(&h);
    assert(start && append_stern && cancel && tick && open && close_world);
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

    // Keep the native focus until cast, then share one begin/finish across both shots.
    mis_call ship{{2, 0}, "125", "6"};
    calls.clear();
    start(&wide); append_stern(&ship);
    assert(calls.empty());
    tick(nullptr);
    assert(calls == "CBP" && zoom > 359);
    shot.start -= std::chrono::seconds(2);
    tick(nullptr);
    assert(calls == "CBPP" && zoom < 360);
    shot.start -= std::chrono::seconds(1);
    tick(nullptr);
    assert(calls == "CBPPT");
    shot.start -= std::chrono::seconds(5);
    tick(nullptr);
    assert(calls == "CBPPTT");
    shot.start -= std::chrono::seconds(1);
    tick(nullptr); tick(nullptr);
    assert(calls == "CBPPTTF" && !shot.planet.kind);

    calls.clear();
    can_cast = false;
    start(&wide); append_stern(&ship); tick(nullptr); tick(nullptr);
    assert(calls == "C" && !shot.planet.kind);
    can_cast = true;
    calls.clear();
    can_track = false;
    start(&wide); append_stern(&ship); tick(nullptr);
    shot.start -= std::chrono::seconds(3);
    tick(nullptr); tick(nullptr);
    assert(calls == "CBPTF" && !shot.planet.kind);
    can_track = true;

    // A continuous move never re-enters begin or snaps to native ship focus.
    calls.clear();
    ship.transition = "arc";
    start(&wide); append_stern(&ship); tick(nullptr);
    assert(calls == "CBSA" && std::abs(camera::output.distance - 180) < .01f);
    shot.start -= std::chrono::seconds(3);
    tick(nullptr);
    auto tailPose = camera::output;
    assert(std::abs(tailPose.distance - 125) < .001f);
    assert(std::abs(tailPose.yaw - std::atan2(.8f,-.6f)) < .001f);
    shot.start -= std::chrono::seconds(5);
    tick(nullptr);
    assert(camera::output.yaw == tailPose.yaw);
    shot.start -= std::chrono::seconds(1);
    tick(nullptr); tick(nullptr);
    assert(calls == "CBSASASAF" && !shot.planet.kind);
    assert(std::abs(camera::Arc::near_angle(3.14f,-3.14f) - 3.14f) < .004f);
    calls.clear();
    start(&wide); append_stern(&ship); tick(nullptr); cancel(&wide);
    tick(nullptr); tick(nullptr);
    assert(calls == "CBSAF");
    calls.clear();
    camera::Arc crossing;
    camera::Scene moving{{0,0,0}, {1,10,-100}, -.001f,1};
    camera::Pose left{}, right{};
    assert(crossing.evaluate(moving, 1, 158, 103, left));
    moving.ship.x += 1;
    moving.bow_x = .001f;
    assert(crossing.evaluate(moving, 1.1f, 158, 103, right));
    assert(std::abs(left.yaw - right.yaw) < .003f);
    assert(right.centre.x == left.centre.x + 1);
    moving.bow_x = moving.bow_z = 0;
    assert(!crossing.evaluate(moving, 1.2f, 158, 103, right));
    ship.transition = "bad";
    start(&wide); append_stern(&ship); tick(nullptr);
    assert(calls.empty() && !shot.planet.kind);

    struct View {
        bool live = true, visible = true, focused = true, occupied = false;
        int saved = 0, restored = 0, dropped = 0;
        bool current(uint64_t w) { return live && w == 7; }
        bool owned_visible(uint32_t id) { return visible && id == 0; }
        bool begin_ship(uint32_t id, float distance) {
            assert(id == 0 && distance == 480);
            if (occupied) return false;
            ++saved;
            return true;
        }
        bool following(uint32_t id) { return id == 0 && focused; }
        void finish() { ++restored; }
        void discard() { ++dropped; }
    } view;
    camera::Follow follow;
    auto pick = [&] { return follow.select({7, 0}, 480); };
    assert(!follow.select({0, 0}, 480) && !follow.select({7, UINT32_MAX}, 480));
    assert(!follow.select({7, 0}, -1) && pick() && !pick());
    follow.stop(); follow.update(view);
    assert(!view.saved && !view.restored);
    view.occupied = true;
    assert(pick()); follow.update(view);
    assert(!follow.busy() && !view.saved);
    view.occupied = false;
    assert(pick());
    for (int i=0; i<100; ++i) follow.update(view);
    assert(view.saved == 1 && follow.busy());
    follow.stop(); follow.stop(); follow.update(view); follow.update(view);
    assert(view.restored == 1 && !follow.busy());
    assert(pick()); follow.update(view);
    view.visible = false; follow.update(view);
    assert(!follow.busy() && view.restored == 2);
    assert(pick()); follow.update(view);
    assert(!follow.busy() && view.saved == 2);
    view.visible = true;
    assert(pick()); follow.update(view);
    view.focused = false; follow.update(view);
    assert(view.restored == 3 && !follow.busy());
    view.focused = true;
    assert(pick()); follow.update(view);
    view.live = false; follow.update(view);
    assert(!follow.busy() && view.dropped == 1 && view.restored == 3);

    struct ChaseView : View {
        float x = 1, z = 0, yaw = 0;
        int frames = 0;
        bool ok = true;
        bool bow(uint32_t id, float& a, float& b) {
            assert(id == 0);
            a = x; b = z;
            return true;
        }
        bool orient(float angle, float pitch, float distance) {
            assert(distance == 480 && pitch == .5f);
            ++frames;
            yaw = angle;
            return ok;
        }
    } cameraView;
    auto stern = [&] { return follow.stern({7, 0}, 480, .5f, .1f); };
    assert(!follow.stern({7, 0}, 480, NAN));
    assert(!follow.stern({7, 0}, 480, .5f, INFINITY));
    assert(!follow.stern({7, 0}, 480, 1.6f));
    assert(stern() && !pick());
    follow.update(cameraView);
    assert(std::abs(cameraView.yaw + 1.4707963f) < .00001f);
    cameraView.x = -.001f; cameraView.z = 1;
    follow.update(cameraView);
    assert(std::abs(cameraView.yaw + 3.042593f) < .00001f);
    follow.stop(); follow.update(cameraView); follow.update(cameraView);
    assert(cameraView.frames == 2 && cameraView.restored == 1);
    cameraView.x = cameraView.z = 0;
    assert(stern()); follow.update(cameraView);
    assert(!follow.busy() && cameraView.restored == 2);
    cameraView.z = 1; cameraView.ok = false;
    assert(stern()); follow.update(cameraView);
    assert(!follow.busy() && cameraView.restored == 3);
    assert(pick()); follow.update(cameraView);
    assert(follow.busy() && cameraView.frames == 3);
    follow.stop(); follow.update(cameraView);
}
