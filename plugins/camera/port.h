// SPDX-License-Identifier: MIT
#pragma once
#include <mis/mis.h>

// Private link seam, not a host ABI extension. One local viewer.
// Only acquire a visible, validated planet in the current world.
// Failed begin owns nothing. finish releases even on restore failure.
// discard must never dereference an expired world.
namespace camera {
bool begin(mis_ref planet) noexcept;
bool pose(float distance) noexcept;
bool finish() noexcept;
void discard() noexcept;
}

namespace camera {
// Snapshot the active native focus before moving the observer.
bool cast() noexcept;
bool track(float distance) noexcept;
}

namespace camera {
struct Point { float x, y, z; };
struct Scene { Point planet, ship; float bow_x, bow_z; };
struct Pose { Point centre; float distance, pitch, yaw; };
// Local presentation only. Revalidate the same subjects before every write.
bool sample(Scene&) noexcept;
bool compose(const Pose&) noexcept;
}
