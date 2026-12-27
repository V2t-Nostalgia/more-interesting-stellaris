// SPDX-License-Identifier: MIT
// Standalone script adapter regression. No game or provider required.
#include "spatial_words.h"
#include <cassert>
#include <map>
#include <string>

struct mis_call {
    mis_ref ref;
    std::map<std::string,const char*> args;
};
namespace {
using Effect = void(*)(mis_call*);
std::map<std::string, Effect> words;
unsigned acquired{}, released{}, discarded{}, rejected{};
bool visible = true;
float shift{};
camera::Pose last{};
}
namespace camera::spatial::native {
bool from_scope(mis_ref r, Subject& out) noexcept {
    out = {3, r.id};
    return r.kind == 2 && visible;
}
bool selected(Subject& out) noexcept { out = {1, 36}; return visible; }
bool resolve(void*, Subject s, Point& out) noexcept {
    out = {float(s.id) + shift, float(s.kind), 0};
    return visible;
}
bool acquire(Pose& out) noexcept { ++acquired; out = {{}, 300, .1f, 0}; return true; }
bool apply(const Pose& p) noexcept { last = p; return true; }
void release() noexcept { ++released; }
void discard() noexcept { ++discarded; }
}

int main() {
    namespace script = camera::spatial::script;
    auto& p = script::player;
    mis_host api{};
    api.effect = [](const mis_word* w, Effect fn) { words.emplace(w->name, fn); };
    api.scope = [](mis_call* c) { return c->ref; };
    api.log = [](mis_call*, const char*) { ++rejected; };
    api.arg = [](mis_call* c, const char* key) {
        auto it = c->args.find(key);
        return it == c->args.end() ? nullptr : it->second;
    };
    script::bind(&api, nullptr);
    assert(words.size() == 3);
    script::live = true;
    mis_call c{{2,0}, {{"anchor","saved"}, {"target","saved"}, {"target_z","-3.5"},
                       {"yaw","-6.25"}, {"pitch",".3"}, {"distance","950.75"}, {"seconds","0.5"}}};
    auto shot = words.at("mis_camera_shot");
    words.at("mis_camera_anchor")(&c);
    c.ref.id = 94;
    words.at("mis_camera_target")(&c);
    shot(&c);
    p.frame(0);
    c.args = {{"anchor","scope"}, {"target","anchor"}, {"yaw","1"},
              {"pitch",".4"}, {"distance","13.5"}, {"seconds","0.125"}};
    for (unsigned i=1; i<=1024; ++i) { c.ref.id=i; shot(&c); }
    shift = 8;
    p.frame(.5);
    assert(last.centre.x == 102 && last.centre.z == -3.5f && acquired == 1);
    p.frame(128.5);
    assert(!p.busy() && last.centre.x == 1032 && last.distance == 13.5f && released == 1);

    c.args["anchor"]="selected";
    c.args["seconds"]="99.25";
    shot(&c); p.frame(200);
    p.stop(); shot(&c); p.frame(201);
    assert(acquired == 3 && released == 2);
    visible = false; p.frame(202);
    assert(!p.busy() && released == 3);
    visible = true;
    c.args["anchor"]="point";
    shot(&c);
    assert(rejected == 1 && !p.busy());
    c.args["anchor_x"]="4"; c.args["anchor_y"]="0"; c.args["anchor_z"]="-2";
    shot(&c); p.frame(300); p.leave();
    assert(!p.busy() && discarded == 1 && released == 3);

    // Two moving subjects share one observer. Pin the orientation source.
    static unsigned body = 36;
    script::facing = [](camera::spatial::Subject key, camera::spatial::Subject& out,
                        float& yaw) noexcept {
        if (key.kind != 1) return false;
        out = {1,body};
        yaw = .25f;
        return true;
    };
    c.ref.id = 10;
    c.args = {{"anchor","selected"},{"target","anchor"},{"yaw_space","anchor"},
              {"yaw",".5"},{"pitch",".4"},{"seconds","2"},{"distance","80"},
              {"from_anchor","scope"},{"from_yaw","0"},{"from_pitch",".5"},
              {"from_distance","160"},{"transition","arc"}};
    shift = 0;
    shot(&c);
    p.frame(400);
    assert(last.centre.x == 10 && last.distance == 160);
    p.frame(401);
    assert(last.centre.x > 10 && last.centre.x < 36);
    shift = 1;
    p.frame(402);
    assert(last.centre.x == 37 && last.yaw == .75f && released == 4);
    c.args.erase("from_anchor");
    c.args.erase("from_yaw");
    c.args.erase("from_pitch");
    c.args["transition"]="cut";
    shot(&c); p.frame(500);
    assert(last.centre.x == 37 && last.distance == 160 && last.yaw == .75f);
    body = 72;
    p.frame(501);
    assert(!p.busy() && last.centre.x == 37 && released == 5);
    script::facing = nullptr;
    shot(&c);
    assert(!p.busy() && rejected == 2);
    c.args.erase("yaw_space");
    c.args.erase("from_distance");
    c.args["anchor"]="scope";
    shot(&c);
    c.args.erase("transition");
    c.args["anchor"]="selected";
    shot(&c);
    p.frame(600); p.frame(602);
    assert(last.centre.x == 11);
    p.frame(603);
    assert(last.centre.x > 11 && last.centre.x < 37);
    visible = false; p.frame(603.5);
    assert(!p.busy() && released == 6);
}
