// SPDX-License-Identifier: MIT
#pragma once
#include "port.h"
#include <cmath>
#include <cstdint>
#include <limits>
#include <numbers>

namespace camera::spatial {
struct Subject { std::uint32_t kind{}, id{}; };
struct Aim { Subject object{}; Point offset{}; };
struct Shot { Aim anchor{}, target{}; float distance{}, yaw{}, pitch{}; double seconds{}; };
using Resolve = bool(*)(void*, Subject, Point&);

namespace detail {
inline bool finite(Point p) noexcept {
    return std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z);
}
inline bool fits(double x) noexcept {
    return std::abs(x) <= (std::numeric_limits<float>::max)();
}
inline bool same(Subject a, Subject b) noexcept {
    return a.kind == b.kind && (!a.kind || a.id == b.id);
}
inline bool valid(const Pose& p) noexcept {
    return finite(p.centre) && p.distance > 0 && std::isfinite(p.distance)
        && std::isfinite(p.yaw) && std::isfinite(p.pitch);
}
// Reduce very large input angles before adding a small turn. Trigonometric
// reduction retains the phase even when the value has no fractional bits.
inline double phase(double a) noexcept {
    if (std::abs(a) <= 2 * std::numbers::pi) return a;
    return std::atan2(std::sin(a),std::cos(a));
}
inline double delta(double a, double b) noexcept {
    constexpr double turn = 2 * std::numbers::pi;
    return std::remainder(phase(b) - phase(a),turn);
}
}

// Angles point from anchor to eye, +Y up, yaw zero on +Z, positive toward +X.
// The timeline owns seconds. A spatial sample does not depend on its duration.
inline bool solve(const Shot& s, Resolve resolve, void* context, Pose& out) noexcept {
    if (!detail::finite(s.anchor.offset) || !detail::finite(s.target.offset) ||
        !(s.distance > 0) || !std::isfinite(s.distance) ||
        !std::isfinite(s.pitch) || !std::isfinite(s.yaw)) return false;
    Point a{}, b{};
    auto read = [&](Subject key, Point& p) {
        return !key.kind || (resolve && resolve(context,key,p) && detail::finite(p));
    };
    try {
        if (!read(s.anchor.object,a)) return false;
        if (detail::same(s.anchor.object,s.target.object)) b = a;
        else if (!read(s.target.object,b)) return false;
    } catch (...) { return false; }
    const auto u = s.anchor.offset, v = s.target.offset;
    const double x = double(b.x)+v.x, y = double(b.y)+v.y, z = double(b.z)+v.z;
    if (!detail::fits(x) || !detail::fits(y) || !detail::fits(z)) return false;
    Pose p{{float(x),float(y),float(z)},s.distance,s.pitch,s.yaw};
    const double dx = (double(a.x)-b.x)+(double(u.x)-v.x);
    const double dy = (double(a.y)-b.y)+(double(u.y)-v.y);
    const double dz = (double(a.z)-b.z)+(double(u.z)-v.z);
    if (dx || dy || dz) {
        const double h = s.distance * std::cos(double(s.pitch));
        const double ex = dx + h*std::sin(double(s.yaw));
        const double ey = dy + s.distance*std::sin(double(s.pitch));
        const double ez = dz + h*std::cos(double(s.yaw));
        const double r = std::hypot(ex,ez), d = std::hypot(r,ey);
        if (!detail::fits(d) || !(float(d)>0)) return false;
        p.distance = float(d);
        p.pitch = float(std::atan2(ey,r));
        if (r>0) p.yaw = float(std::atan2(ex,ez));
    }
    out = p;
    return true;
}

inline bool blend(const Pose& a, const Pose& b, double t, Pose& out) noexcept {
    if (!(t>=0 && t<=1) || !detail::valid(a) || !detail::valid(b)) return false;
    const double u = t*t*(3-2*t);
    auto mix = [u](double x,double y) { return float(std::lerp(x,y,u)); };
    auto angle = [u](double x,double y) { return float(detail::phase(x)+u*detail::delta(x,y)); };
    out = {{mix(a.centre.x,b.centre.x),mix(a.centre.y,b.centre.y),mix(a.centre.z,b.centre.z)},
           mix(a.distance,b.distance),angle(a.pitch,b.pitch),angle(a.yaw,b.yaw)};
    return true;
}
}
