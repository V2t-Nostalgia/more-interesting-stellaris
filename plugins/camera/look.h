// SPDX-License-Identifier: MIT
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace camera {
// Local offsets only. Apply to a fresh ship-relative pose on every frame.
class Look {
    struct Offset { float yaw{}, pitch{}, zoom{}; };
    Offset value_{}, start_{};
    std::uint64_t since_{};
    bool returning_{};
    static constexpr float circle = 6.283185307f;
    static constexpr float sensitivity = .006f;

    void advance(std::uint64_t ms) noexcept {
        if (!returning_) return;
        if (ms < since_ || ms - since_ >= 750) {
            reset();
            return;
        }
        const float t = float(ms - since_) / 750;
        const float left = (1 - t) * (1 - t) * (1 + 2 * t);
        value_ = {start_.yaw * left, start_.pitch * left, start_.zoom * left};
    }

public:
    void reset() noexcept { *this = Look{}; }
    void drag(float dx, float dy) noexcept {
        if (!std::isfinite(dx) || !std::isfinite(dy) || (!dx && !dy)) return;
        returning_ = false;
        value_.yaw = std::remainder(value_.yaw + dx * sensitivity, circle);
        value_.pitch = std::clamp(value_.pitch + dy * sensitivity, -1.5f, 1.5f);
    }
    void wheel(float steps) noexcept {
        if (!std::isfinite(steps) || !steps) return;
        returning_ = false;
        value_.zoom = std::clamp(value_.zoom - steps * .20f, -6.f, 6.f);
    }
    void home(std::uint64_t ms) noexcept {
        if (returning_) return;
        start_ = value_;
        since_ = ms;
        returning_ = true;
    }
    void apply(float& yaw, float& pitch, float& distance, std::uint64_t ms) noexcept {
        advance(ms);
        yaw += value_.yaw;
        if (value_.pitch) {
            const float base = pitch;
            pitch = std::clamp(pitch + value_.pitch, std::min(.10f, base), std::max(1.40f, base));
            if (!returning_) value_.pitch = pitch - base;
        }
        if (value_.zoom && distance > 0) {
            const float base = distance;
            distance = std::clamp(base * std::exp(value_.zoom), std::min(60.f, base), std::max(800.f, base));
            if (!returning_) value_.zoom = std::log(distance / base);
        }
    }
};
}
