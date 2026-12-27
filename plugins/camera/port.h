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
