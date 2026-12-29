// SPDX-License-Identifier: MIT
#pragma once
#include "spatial_native.h"
#include <charconv>
#include <chrono>
#include <optional>
#include <list>
#include <map>
#include <string>
#include <cmath>
#include "storyboard.h"
#include <string_view>

namespace camera::spatial::script {
#ifdef MIS_CAMERA_SPATIAL_BORROW
inline constexpr char scopes[] = "planet country fleet ship";
#else
inline constexpr char scopes[] = "planet country";
#endif

// Capture engine references while the SDK callback is still alive.
// Only provider-owned, world-local Subject values survive this call.
struct Sources {
    Subject anchor{}, target{};

    static bool capture(const mis_host& api, mis_call* call, Subject& out) noexcept {
        Subject subject{};
        out = {};
        const auto ref = api.scope(call);
        if (!ref.kind || ref.id == UINT32_MAX || !native::from_scope(ref, subject) || !subject.kind)
            return false;
        out = subject;
        return true;
    }
};

template<class T>
bool scalar(const char* text, T& out) noexcept {
    if (!text || !*text) return false;
    const auto end = text + std::char_traits<char>::length(text);
    auto result = std::from_chars(text, end, out);
    return result.ec == std::errc{} && result.ptr == end && std::isfinite(out);
}

struct Reader {
    const mis_host& api;
    mis_call* call;
    const Sources& saved;
    Subject scope{}, selection{};

    const char* get(const char* key) const { return api.arg(call, key); }

    bool aim(Aim& out, const Aim* anchor) {
        const char* arg = get(anchor ? "target" : "anchor");
        if (!arg) return false;
        const std::string_view name(arg);
        if (name == "scope") {
            if (!scope.kind && !Sources::capture(api, call, scope)) return false;
            out.object = scope;
        } else if (name == "selected") {
            if (!selection.kind && (!native::selected(selection) || !selection.kind)) return false;
            out.object = selection;
        } else if (name == "saved") {
            out.object = anchor ? saved.target : saved.anchor;
            if (!out.object.kind) return false;
        } else if (name == "anchor" && anchor) {
            out = *anchor;
        } else if (name != "point") return false;

        auto axis = [&](const char* key, float& value) {
            const char* val = get(key);
            if (!val) return name != "point";
            return scalar(val, value);
        };
        return axis(anchor ? "target_x" : "anchor_x", out.offset.x) &&
               axis(anchor ? "target_y" : "anchor_y", out.offset.y) &&
               axis(anchor ? "target_z" : "anchor_z", out.offset.z);
    }

    bool read(Shot& out) {
        return scalar(get("distance"), out.distance) && out.distance > 0 &&
               scalar(get("yaw"), out.yaw) && scalar(get("pitch"), out.pitch) &&
               scalar(get("seconds"), out.seconds) && out.seconds > 0 &&
               aim(out.anchor, nullptr) && aim(out.target, &out.anchor);
    }
};

// Optional presentation capability. A heading belongs to a specific body.
// A group may have no unique body. Never substitute a different member.
using Facing = bool(*)(Subject, Subject&, float&) noexcept;
inline Facing facing{};

struct Key {
    Shot end{};
    std::optional<Shot> opening{};
    Subject basis{};

    bool relative(bool gaze_at_body) noexcept {
        if (!facing) return false;
        basis = end.anchor.object;
        Subject body{};
        float angle{};
        if (!basis.kind || !facing(basis, body, angle) || !body.kind ||
            !std::isfinite(angle)) return false;
        end.anchor.object = body;
        if (gaze_at_body) end.target.object = body;
        return true;
    }

    bool read(Reader& r) {
        if (!r.read(end)) return false;
        const char* mode = r.get("transition");
        const bool cut = mode && std::string_view(mode) == "cut";
        if (mode && !cut && std::string_view(mode) != "arc") return false;

        if (const auto space = r.get("yaw_space")) {
            if (std::string_view(space) != "anchor" ||
                !relative(std::string_view(r.get("target")) == "anchor")) return false;
        }
        if (cut) opening = end;
        if (const auto from = r.get("from_anchor")) {
            if (cut || std::string_view(from) != "scope") return false;
            Subject subject = r.scope;
            if (!subject.kind && !Sources::capture(r.api, r.call, subject)) return false;
            opening.emplace();
            opening->anchor.object = opening->target.object = subject;
            if (!scalar(r.get("from_yaw"), opening->yaw) ||
                !scalar(r.get("from_pitch"), opening->pitch) ||
                !r.get("from_distance")) return false;
        } else if (r.get("from_yaw") || r.get("from_pitch")) return false;
        if (const auto distance = r.get("from_distance")) {
            if (!opening || !scalar(distance, opening->distance) ||
                !(opening->distance > 0)) return false;
        }
        return true;
    }

    bool live_end(Shot& out) const noexcept {
        out = end;
        if (!basis.kind) return true;
        Subject body{};
        float angle{};
        if (!facing || !facing(basis, body, angle) ||
            !detail::same(body, end.anchor.object) || !std::isfinite(angle)) return false;
        out.yaw += angle;
        return true;
    }
};

// All camera writes are local frame work. A cancellation can be followed
// immediately by new shots: restore the old session before acquiring again.
class Player {
    std::vector<Key> queue;
    std::size_t index{};
    double elapsed{};

    // Only the active segment and its immediate predecessor are live.
    // Timeline retains the short angular branch within each segment.
    bool sample(double now, Pose& pose, bool& done) noexcept {
        const double time = now - start;
        while (index + 1 < queue.size() && time - elapsed >= queue[index].end.seconds) {
            elapsed += queue[index++].end.seconds;
            timeline.reset();
        }
        const Key& key = queue[index];
        Shot end{}, left{};
        if (!key.live_end(end)) return false;
        const movie::Keys segment{&end, 1};
        const double t = time - elapsed;
        if (key.opening) {
            left = *key.opening;
            if (key.basis.kind && detail::same(left.anchor.object, end.anchor.object))
                left.yaw = end.yaw;
        } else if (index) {
            if (!queue[index-1].live_end(left)) return false;
        } else return timeline.sample(segment, origin, t, native::resolve, nullptr, pose, done);
        return timeline.sample_from(segment, left, t, native::resolve, nullptr, pose, done);
    }
    movie::Timeline timeline;
    Pose origin{};
    double start{};
    bool owned{}, stopping{};

    void restore() noexcept {
        if (owned) {
            owned = false;
            native::release();
        }
        stopping = false;
    }
public:
    std::size_t segment() const noexcept { return index; }
    double position(double now) const noexcept { return owned ? now-start : 0; }
    void load(std::vector<Key> keys) noexcept { stop(); queue.swap(keys); }
    bool busy() const noexcept { return owned || !queue.empty(); }
    void append(const Shot& item) { queue.push_back(Key{item}); }
    void append_key(const Key& key) { queue.push_back(key); }
    void stop() noexcept {
        queue.clear();
        index = 0;
        elapsed = 0;
        timeline.reset();
        stopping = owned;
    }
    void leave() noexcept {
        stop();
        if (owned) native::discard();
        owned = stopping = false;
    }
    void frame(double now) noexcept {
        if (stopping) restore();
        if (queue.empty()) return;
        if (!owned) {
            if (!native::acquire(origin)) { stop(); return; }
            owned = true;
            start = now;
        }
        Pose pose{};
        bool done{};
        if (sample(now, pose, done) &&
            native::apply(pose) && !done) return;
        stop();
        restore();
    }
};

// The FIFO owns one Player per pending work. All keys in that Player
// inherit the same root and audience. Only the head can hold a snapshot.
struct Work {
    std::string root;
    uint32_t audience;
    auto operator<=>(const Work&) const = default;
};
class Playlist {
    struct Entry { Work work; Player shots; bool retiring{}; };
    std::list<Entry> pending;
    std::map<Work,Sources> saved;
public:
    bool busy() const noexcept { return !pending.empty(); }
    Sources& subjects(const Work& work) { return saved[work]; }
    const Sources& read(const Work& work) const noexcept {
        static const Sources empty{};
        auto it = saved.find(work);
        return it == saved.end() ? empty : it->second;
    }
    void append(const Work& work, const Key& key) {
        for (auto& entry : pending) {
            if (!entry.retiring && entry.work == work) {
                entry.shots.append_key(key);
                return;
            }
        }
        Entry entry{work, {}};
        entry.shots.append_key(key);
        pending.push_back(std::move(entry));
    }
    void stop(const Work& work) noexcept {
        saved.erase(work);
        for (auto i = pending.begin(); i != pending.end(); ++i) {
            if (i->retiring || i->work != work) continue;
            i->shots.stop();
            // An acquired view is returned only on its next local frame.
            if (i->shots.busy()) i->retiring = true;
            else pending.erase(i);
            return;
        }
    }
    void leave() noexcept {
        if (busy()) pending.front().shots.leave();
        pending.clear();
        saved.clear();
    }
    void frame(double now) noexcept {
        if (!busy()) return;
        auto& head = pending.front();
        if (!native::local(head.work.audience)) { leave(); return; }
        head.shots.frame(now);
        if (!head.shots.busy()) {
            if (!head.retiring) saved.erase(head.work);
            const bool resume = head.retiring;
            pending.pop_front();
            if (resume) frame(now);
        }
    }
};
inline Playlist player;
inline const mis_host* api{};
inline bool live{};
inline bool (*other_busy)(){};

template<class Fn>
void local_request(mis_call* call, Fn fn) noexcept {
    if (!live) return;
    try {
        uint32_t audience{};
        auto root = native::request(call, audience);
        if (root && *root) fn(Work{root, audience});
    } catch (...) { api->log(call, "camera: cannot allocate request"); }
}
inline void stop(mis_call* call) {
    local_request(call, [](const Work& work) { player.stop(work); });
}
inline void remember(mis_call* call, Subject Sources::*field) {
    local_request(call, [&](const Work& work) {
        Subject value{};
        if (Sources::capture(*api, call, value)) player.subjects(work).*field = value;
        else api->log(call, "camera: current scope is not a visible spatial subject");
    });
}
inline void enqueue(mis_call* call) {
    local_request(call, [&](const Work& work) {
        if (other_busy && other_busy()) {
            api->log(call, "camera: another camera is active");
            return;
        }
        Key key{};
        Reader reader{*api, call, player.read(work)};
        if (!key.read(reader)) {
            api->log(call, "mis_camera_shot: invalid parameters or unavailable subject");
            return;
        }
        player.append(work, key);
    });
}
inline void frame() noexcept {
    using namespace std::chrono;
    player.frame(duration<double>(steady_clock::now().time_since_epoch()).count());
}
inline void bind(const mis_host* h, bool (*busy)(), void (*submit)(mis_call*) = enqueue) {
    api = h;
    other_busy = busy;
    static const mis_word anchor{"mis_camera_anchor", scopes, "", "Remember this scope as camera anchor."};
    static const mis_word target{"mis_camera_target", scopes, "", "Remember this scope as gaze target."};
    static const mis_word shot{"mis_camera_shot", scopes,
        "anchor:string target:string distance:float yaw:float pitch:float seconds:float",
        "Append a local camera move. Angles in radians, time in seconds."};
    h->effect(&anchor, [](mis_call* c) { remember(c, &Sources::anchor); });
    h->effect(&target, [](mis_call* c) { remember(c, &Sources::target); });
    h->effect(&shot, submit);
}
}
