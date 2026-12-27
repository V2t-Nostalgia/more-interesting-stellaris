// SPDX-License-Identifier: MIT
#pragma once
#include "port.h"
#include "../viewer/viewer.h"

namespace camera::spatial::native {
using Viewer = helm_movie::Viewer<Pose>;
// One owner-thread instance for the whole delivery. A joint build links
// the driver's implementation here and borrows its stable Control.
#ifdef MIS_JOINT_HELM
Viewer& viewer() noexcept;
#else
inline Viewer& viewer() noexcept { static Viewer local; return local; }
#endif
}
