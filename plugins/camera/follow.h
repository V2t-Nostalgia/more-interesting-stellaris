// SPDX-License-Identifier: MIT
#pragma once
#include <cstdint>
#include <cmath>

namespace camera {
struct Subject {
    std::uint64_t world; // Nonzero world generation, not an address.
    std::uint32_t ship;  // Full reference including generation.
};

// One per local viewer. The view owns the shared camera lease and snapshot.
// All methods run on the local presentation thread.
class Follow {
    Subject target_{};
    float distance_{};
    struct Stern { float pitch, offset; };
    Stern stern_{};
    bool chase_{};
    bool acquired_{}, stopping_{};

    void reset() noexcept {
        target_ = {};
        acquired_ = stopping_ = false;
    }
public:
    Follow() = default;
    Follow(const Follow&) = delete;
    Follow& operator=(const Follow&) = delete;

    bool busy() const noexcept { return target_.world != 0; }
    bool select(Subject target, float distance) noexcept {
        if (busy() || !target.world || target.ship == UINT32_MAX ||
            !(distance >= 60 && distance <= 12600)) return false;
        target_ = target;
        distance_ = distance;
        chase_ = false;
        return true;
    }
    // Radians. The view maps geometric yaw to the native rotation convention.
    bool stern(Subject target, float distance, float pitch, float offset = 0) noexcept {
        if (!(pitch > 0 && pitch < 1.57079633f) ||
            !std::isfinite(offset) || !select(target, distance)) return false;
        stern_ = {pitch, offset};
        chase_ = true;
        return true;
    }
    void stop() noexcept {
        if (busy()) stopping_ = true;
    }

private:
    template<class View>
    bool aim(View& view) const noexcept {
        if (!chase_) return true;
        if constexpr (requires(float& x, float& z) {
            view.bow(target_.ship, x, z);
            view.orient(x, z, distance_);
        }) {
            float x{}, z{};
            if (!view.bow(target_.ship, x, z) || !std::isfinite(x) ||
                !std::isfinite(z) || (x == 0 && z == 0)) return false;
            const float yaw = std::atan2(-x, -z) + std::remainder(stern_.offset, 6.28318531f);
            return view.orient(std::remainder(yaw, 6.28318531f), stern_.pitch, distance_);
        } else {
            return false;
        }
    }
public:
    // Call on each local update and once on world loss. Native focus
    // tracks the ship. Never rebind a fleet or chase a stale reference.
    template<class View>
    void update(View& view) noexcept {
        if (!busy()) return;
        if (!view.current(target_.world)) {
            if (acquired_) view.discard();
            reset();
            return;
        }
        if (!stopping_ && !acquired_) {
            if (!view.owned_visible(target_.ship) ||
                !view.begin_ship(target_.ship, distance_)) {
                reset();
                return;
            }
            acquired_ = true;
            if (aim(view)) return;
        } else if (!stopping_ && view.owned_visible(target_.ship) &&
            view.following(target_.ship) && aim(view)) return;
        if (acquired_) view.finish();
        reset();
    }
};
}
