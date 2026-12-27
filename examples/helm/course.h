// SPDX-License-Identifier: MIT
#pragma once
#include "../../plugins/input/held.h"

namespace helm {
enum Key : unsigned { forward=1, brake=2, left=4, right=8 };
enum class Button { none, launch, port, starboard, slow, leave };

// Two legs on an isolated training course. No retries of unconfirmed presses.
struct Course {
    mis::input::Held keys;
    bool launched=false, moving=false, turned=false, slowed=false;
    Button sample(bool idle, bool point) {
        if (!keys.engaged) return Button::none;
        const auto held = keys.down;
        if (!launched) {
            if (!idle) keys.cancel();
            else if ((held & (forward|brake)) == forward) {
                launched=true;
                return Button::launch;
            }
            return Button::none;
        }
        if (point) moving=true;
        if ((held & (brake|forward)) == brake && point && !slowed) {
            slowed=true;
            return Button::slow;
        }
        if (idle && moving && !turned && !(held & brake)) {
            auto turn=held & (left|right);
            if (turn==left || turn==right) {
                turned=true;
                return turn==left ? Button::port : Button::starboard;
            }
        }
        return Button::none;
    }
    Button exit() {
        keys.cancel();
        return slowed ? Button::leave : Button::none;
    }
};
}
