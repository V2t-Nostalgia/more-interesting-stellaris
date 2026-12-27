// SPDX-License-Identifier: MIT
#pragma once
#include "port.h"
#include <algorithm>
#include <cmath>

namespace camera {
// World-space orbit about a moving subject. Yaw points from centre to eye.
class Arc {
    bool started_{};
    float opening_{}, elevation_{}, tail_{}, side_{};
    static float ease(float x) noexcept {
        x = std::clamp(x, 0.f, 1.f);
        return x*x*(3 - 2*x);
    }
public:
    static float near_angle(float reference, float angle) noexcept {
        return reference + std::remainder(angle - reference, 6.283185307f);
    }
    bool evaluate(const Scene& s, float t, float from, float to, Pose& p) noexcept {
        if (!std::isfinite(s.bow_x) || !std::isfinite(s.bow_z) ||
            (s.bow_x == 0 && s.bow_z == 0)) return false;
        const float stern = std::atan2(-s.bow_x, -s.bow_z);
        if (!started_) {
            const float dx = s.ship.x - s.planet.x, dz = s.ship.z - s.planet.z;
            const float radius = std::hypot(dx, dz);
            if (!(radius > 0)) return false;
            opening_ = std::atan2(dx, dz);
            elevation_ = std::clamp(std::atan2(s.ship.y - s.planet.y, radius), .16f, .95f);
            tail_ = near_angle(opening_, stern);
            side_ = tail_ < opening_ ? -1.f : 1.f;
            started_ = true;
        }
        tail_ = near_angle(tail_, stern);
        const float u = ease(t);
        const float swing = ease((t - .18f) / .82f);
        const float side = side_;
        const float orbit = opening_ + side*(.125f + .11f*ease(t/.42f));
        p.yaw = std::lerp(orbit, tail_, swing);
        p.pitch = std::lerp(elevation_ + .09f, .36f, u);
        p.distance = from * std::exp(std::log(to / from)*u);
        // Start with the bright limb in frame. Leave headroom along the course.
        const float pan = side * p.distance * (.205f - .25f*ease(t/.47f)) * (1 - swing);
        p.centre = { s.ship.x - pan * std::cos(p.yaw),
                     s.ship.y + p.distance * (.035f + .052f*u),
                     s.ship.z + pan * std::sin(p.yaw) };
        return std::isfinite(p.centre.x) && std::isfinite(p.centre.y) &&
               std::isfinite(p.centre.z) && std::isfinite(p.yaw) && std::isfinite(p.pitch);
    }
};
}
