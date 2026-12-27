// SPDX-License-Identifier: MIT
#pragma once

namespace camera {
struct Point { float x, y, z; };
struct Pose { Point centre; float distance, pitch, yaw; };
}
