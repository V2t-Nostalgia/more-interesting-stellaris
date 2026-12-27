// SPDX-License-Identifier: MIT
#pragma once
#include "spatial.h"
#include <span>
#include <vector>
#include <utility>

namespace movie {
using Sequence = std::vector<camera::spatial::Shot>;
using Keys = std::span<const camera::spatial::Shot>;

// One segment per destination key. The first segment starts at the supplied
// pose. A repeated key follows the same live composition for another segment.
class Timeline {
    using Pose = camera::Pose;
    using Resolve = camera::spatial::Resolve;
    using Shot = camera::spatial::Shot;
    struct Branch {
        double left{}, right{};
        double mix(double a, double b, double u, bool keep) noexcept {
            using camera::spatial::detail::delta;
            if (keep) {
                left += delta(left,a);
                right += delta(right,b);
            } else {
                left = camera::spatial::detail::phase(a);
                right = left + delta(left,b);
            }
            return std::lerp(left,right,u);
        }
    };
    Branch yaw_{}, pitch_{};
    std::size_t previous_{};
    bool tracking_{};
    Pose last_{};

    // At most four distinct endpoints per evaluation. Cache by full identity
    // so shared subjects cannot move between two reads of the same frame.
    struct Frame {
        using Subject = camera::spatial::Subject;
        Resolve read;
        void* context;
        struct Entry { Subject key; camera::Point value; } entries[4]{};
        unsigned count{};
        static bool fetch(void* raw, Subject key, camera::Point& p) {
            auto& f = *static_cast<Frame*>(raw);
            for (unsigned i=0; i<f.count; ++i) {
                if (camera::spatial::detail::same(key,f.entries[i].key)) {
                    p = f.entries[i].value;
                    return true;
                }
            }
            if (!f.read || !f.read(f.context,key,p)) return false;
            f.entries[f.count++] = {key,p};
            return true;
        }
    };
    friend class Playback;
    bool evaluate(Keys keys, const Pose& start, std::size_t i, double local,
                  Resolve read, void* ctx, Pose& result, const Shot* opening=nullptr) noexcept {
        using namespace camera::spatial;
        Frame f{read,ctx};
        Pose a=start,b{},p{};
        if (i == keys.size()) {
            if (!solve(keys.back(),Frame::fetch,&f,p)) return false;
        } else {
            const Shot* left = i ? &keys[i-1] : opening;
            if (left && !solve(*left,Frame::fetch,&f,a)) return false;
            if (!solve(keys[i],Frame::fetch,&f,b)) return false;
            const double t=local/keys[i].seconds;
            if (!blend(a,b,t,p)) return false;
            const bool keep=tracking_ && previous_==i;
            // Lock the short branch on entry. Re-selecting it each frame
            // would flip the camera when live endpoints straddle a half turn.
            const double u=t*t*(3-2*t);
            p.yaw=float(yaw_.mix(a.yaw,b.yaw,u,keep));
            p.pitch=float(pitch_.mix(a.pitch,b.pitch,u,keep));
        }
        if (tracking_) {
            p.yaw=float(last_.yaw+detail::delta(last_.yaw,p.yaw));
            p.pitch=float(last_.pitch+detail::delta(last_.pitch,p.pitch));
        }
        previous_=i;
        tracking_=true;
        result=last_=p;
        return true;
    }
    static void advance(Keys keys, std::size_t& i, double& local, double dt) noexcept {
        while (i<keys.size()) {
            const double left=keys[i].seconds-local;
            if (dt<left) {
                local+=dt;
                if (local<keys[i].seconds) return;
                dt=0;
            } else dt-=left;
            local=0;
            ++i;
        }
    }
public:
    static bool valid(Keys keys) noexcept {
        if (keys.empty()) return false;
        for (const auto& s:keys) {
            if (!(s.seconds>0) || !std::isfinite(s.seconds) ||
                !camera::spatial::detail::valid({s.anchor.offset,s.distance,s.pitch,s.yaw}) ||
                !camera::spatial::detail::finite(s.target.offset)) return false;
        }
        return true;
    }
    void reset() noexcept { *this=Timeline{}; }

    // Absolute time for editor scrubbing. Reset on discontinuous seeks/edits.
    // On failure neither output is changed. Past the end, sample the last key.
    bool sample(Keys keys, const Pose& start, double elapsed, Resolve read,
                void* ctx, Pose& result, bool& done) noexcept {
        if (!valid(keys) || !std::isfinite(elapsed) || elapsed<0 ||
            !camera::spatial::detail::valid(start)) return false;
        std::size_t i=0;
        double local=0;
        advance(keys,i,local,elapsed);
        if (!evaluate(keys,start,i,local,read,ctx,result)) return false;
        done=i==keys.size();
        return true;
    }

    // For authored starts that themselves move. The opening is a spatial
    // constraint only; the first destination still supplies the duration.
    bool sample_from(Keys keys, const Shot& opening, double elapsed, Resolve read,
                     void* ctx, Pose& result, bool& done) noexcept {
        if (!valid(keys) || !std::isfinite(elapsed) || elapsed<0) return false;
        std::size_t i=0;
        double local=0;
        advance(keys,i,local,elapsed);
        if (!evaluate(keys,{},i,local,read,ctx,result,&opening)) return false;
        done=i==keys.size();
        return true;
    }
};

// Callbacks run synchronously on one presentation thread and must not reenter.
// acquire returns the opening pose and retains the restore snapshot externally.
struct Output {
    camera::spatial::Resolve resolve{};
    void* context{};
    bool (*acquire)(camera::Pose&) noexcept{};
    bool (*apply)(const camera::Pose&) noexcept{};
    void (*release)() noexcept{};
    void (*discard)() noexcept{};
};

class Playback {
    Output port_{};
    Timeline line_{};
    Sequence keys_;
    camera::Pose start_{};
    std::size_t index_{};
    double local_{};
    bool held_{}, paused_{};

    void close(bool expired) noexcept {
        if (!std::exchange(held_,false)) return;
        paused_=false;
        keys_.clear();
        line_.reset();
        if (expired) port_.discard();
        else port_.release();
        port_={};
    }
public:
    Playback()=default;
    Playback(const Playback&)=delete;
    Playback& operator=(const Playback&)=delete;
    ~Playback() { invalidate(); }

    bool active() const noexcept { return held_; }
    bool paused() const noexcept { return paused_; }
    void pause(bool value) noexcept { paused_=held_ && value; }
    void stop() noexcept { close(false); }
    void invalidate() noexcept { close(true); }

    // Snapshot edits before taking the camera. A busy start never preempts.
    bool start(Keys keys, Output output) noexcept {
        if (held_ || !Timeline::valid(keys) || !output.acquire || !output.apply ||
            !output.release || !output.discard) return false;
        try { keys_.assign(keys.begin(),keys.end()); }
        catch (...) { return false; }
        if (!output.acquire(start_)) { keys_.clear(); return false; }
        port_=output;
        held_=true;
        index_=0;
        local_=0;
        return tick(0);
    }

    // True includes the final successful sample. Check active() for completion.
    // Pause freezes the playhead only. Visibility and positions stay live.
    bool tick(double dt) noexcept {
        if (!held_) return false;
        if (!std::isfinite(dt) || dt<0) { stop(); return false; }
        if (!paused_) Timeline::advance(keys_,index_,local_,dt);
        camera::Pose frame{};
        if (!camera::spatial::detail::valid(start_) ||
            !line_.evaluate(keys_,start_,index_,local_,port_.resolve,port_.context,frame) ||
            !port_.apply(frame)) { stop(); return false; }
        if (index_==keys_.size()) stop();
        return true;
    }
};
}
