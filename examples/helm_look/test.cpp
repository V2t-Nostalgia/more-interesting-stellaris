// SPDX-License-Identifier: MIT
#include "../../plugins/camera/look.h"
#include <cassert>
#include <cmath>

int main() {
    camera::Look look;
    float yaw, pitch, distance;
    auto frame = [&](unsigned ms, float stern = .7f) {
        yaw = stern;
        pitch = .30f;
        distance = 87.f;
        look.apply(yaw, pitch, distance, ms);
    };
    frame(0);
    assert(yaw == .7f && pitch == .30f && distance == 87.f);
    look.drag(262, 70);
    look.wheel(-6);
    frame(100);
    assert(std::abs(yaw - .7f - 1.572f) < .001f && pitch > .71f && distance > 280);
    const float far = distance;
    frame(5000, -2);
    assert(std::abs(yaw + 2 - 1.572f) < .001f && distance == far);
    look.wheel(3);
    frame(5100);
    assert(distance < far && distance > 87.f);
    look.home(5200);
    frame(5575);
    assert(std::abs(yaw - .7f - .786f) < .001f);
    look.home(5600); // Auto-repeat must not stretch the return.
    frame(5950);
    assert(yaw == .7f && pitch == .30f && distance == 87.f);
    look.drag(10000, -1000);
    look.wheel(100);
    frame(6000);
    assert(std::abs(yaw - .7f) < 3.142f && pitch <= .101f && distance == 60.f);
    look.drag(0, 10);
    look.wheel(-1);
    frame(6100);
    assert(pitch > .15f && distance > 65.f);
    look.home(6200);
    frame(6400);
    look.drag(50, 0);
    frame(6500);
    const float held = yaw;
    frame(8000);
    assert(yaw == held);
    look.reset();
    look.drag(NAN, 0);
    look.wheel(INFINITY);
    frame(9000);
    assert(yaw == .7f && pitch == .30f && distance == 87.f);
}
