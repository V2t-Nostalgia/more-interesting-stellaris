// SPDX-License-Identifier: MIT
#pragma once
#include <cmath>
#include <cstdint>

namespace helm {
// Local presentation only. One instance per Course, sharing the viewer's Follow.
class Chase {
    bool driving_{}, acquired_{}, first_{};
    float angle_{};
    std::uint64_t last_{};
public:
    template<class Follow, class Subject>
    bool sync(Follow& follow, bool active, Subject ship, float distance, float pitch) {
        if (active != driving_) {
            driving_=active;
            if (active) {
                first_=true;
                acquired_=follow.stern(ship,distance,pitch);
            } else {
                if (acquired_) follow.stop();
                acquired_=false;
            }
        }
        return acquired_;
    }
    // Call after the single shared follow.update(view), including on release.
    template<class Follow>
    void observe(const Follow& follow) {
        if (!follow.busy()) acquired_=false;
    }
    // Apply only to this ride's View::orient, before native convention conversion.
    float ease(float yaw, std::uint64_t ms) {
        constexpr float circle=6.28318531f;
        if (first_ || ms<last_) angle_=yaw;
        else {
            const float weight=-std::expm1(-float(ms-last_)/160.f);
            angle_=std::remainder(angle_+weight*std::remainder(yaw-angle_,circle),circle);
        }
        first_=false;
        last_=ms;
        return angle_;
    }
};
}
