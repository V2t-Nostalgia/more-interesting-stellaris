// SPDX-License-Identifier: MIT
#pragma once
#include "spatial_native.h"
#include <cmath>

namespace camera::spatial::provider {
// Implemented by the verified presentation host. All calls are owner-thread
// only. Objects are local to the current world. Never persist their ids.
#ifndef MIS_SPATIAL_API
#define MIS_SPATIAL_API
#endif
MIS_SPATIAL_API const char* request(mis_call*, uint32_t& audience) noexcept;
MIS_SPATIAL_API bool local(uint32_t audience) noexcept;
struct View {
    std::uint64_t world;
    std::uint32_t system, observer;
    Pose pose;
    Point eye;
};
using Visit = void(*)(void*, Subject, const char*, Point);
struct MIS_SPATIAL_API Source {
    bool heading(Subject, Subject&, float&) noexcept;
    bool inspect(View&) noexcept;
    bool enumerate(void*, Visit) noexcept;
    bool current() noexcept;
    bool selection(Subject&) noexcept;
    bool scope(mis_ref,Subject&) noexcept;
    bool visible_position(Subject,Point&) noexcept;
    bool begin(Pose&) noexcept;
    bool write(const Pose&) noexcept;
    void finish() noexcept;
    void forget() noexcept;
};
MIS_SPATIAL_API Source& source() noexcept;
}
