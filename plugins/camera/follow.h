// SPDX-License-Identifier: MIT
#pragma once
#include <cstdint>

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
        return true;
    }
    void stop() noexcept {
        if (busy()) stopping_ = true;
    }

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
            return;
        }
        if (!stopping_ && view.owned_visible(target_.ship) &&
            view.following(target_.ship)) return;
        if (acquired_) view.finish();
        reset();
    }
};
}
