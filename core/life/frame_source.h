// SPDX-License-Identifier: MPL-2.0
#pragma once
#include "bind.h"
namespace mis::life {
// Trusted delivery only. Store edges here, never invoke during registration.
// Supply a fresh generation per world and increasing serials on the owner thread.
struct FrameSource { Install install; Remove remove; Withdraw withdraw; };
FrameSource verified_frames() noexcept;
}
