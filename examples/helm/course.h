// SPDX-License-Identifier: MIT
#pragma once
#include "../../plugins/input/held.h"

namespace helm {
enum Key : unsigned { forward=1, brake=2, left=4, right=8 };
enum class Button { none, launch, port, starboard, slow, leave };

// Local. There is no heading or destination in the input channel.
struct Course {
    mis::input::Held keys;
    bool launched=false, pending=false, slowed=false;
    Button sample(bool idle, bool point) {
        if (!keys.engaged) return Button::none;
        const auto held=keys.down;
        if (!launched) {
            if (!idle) keys.cancel();
            else if ((held & (forward|brake))==forward) {
                launched=pending=true;
                return Button::launch;
            }
            return Button::none;
        }
        if (point) pending=false;
        if (held & brake) {
            if (point && !slowed && !(held & forward)) {
                slowed=true;
                return Button::slow;
            }
            return Button::none;
        }
        if (!idle || pending) return Button::none;
        const auto turn=held & (left|right);
        if (turn==(left|right) || !(held & (forward|left|right))) return Button::none;
        pending=true;
        return turn==left ? Button::port : turn==right ? Button::starboard : Button::launch;
    }
    Button exit() {
        keys.cancel();
        return launched ? Button::leave : Button::none;
    }
};
}
