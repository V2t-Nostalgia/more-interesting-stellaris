// SPDX-License-Identifier: MIT
#pragma once
#include "../../plugins/input/held.h"

namespace helm {
enum Key : unsigned { forward=1, brake=2, left=4, right=8 };
enum class Button { none, launch, port, starboard, slow, leave };

// Simulation-side receipt. Identities are opaque, scoped to one live world.
// A point order alone is not evidence of provenance.
struct Leg {
    unsigned long long world=0, action=0;
    unsigned fleet=0, ship=0, system=0;
    long long x=0, y=0;
    bool matches(const Leg& actual) const {
        return world && action && world==actual.world && action==actual.action &&
               fleet==actual.fleet && ship==actual.ship && system==actual.system &&
               x==actual.x && y==actual.y;
    }
    bool owns(const Leg& actual, unsigned actions, unsigned waiting,
              bool point, long long target_x, long long target_y) const {
        return matches(actual) && actions==1 && !waiting && point &&
               x==target_x && y==target_y;
    }
};

// Local. A change of direction can interrupt an acknowledged leg.
// The simulation must revalidate ownership when executing the button.
struct Course {
    mis::input::Held keys;
    bool launched=false, pending=false, slowed=false;
    unsigned previous=0, last_turn=0;
    int issued=-1;
    Button sample(bool idle, bool point, bool own, unsigned serial, int tick) {
        if (!keys.engaged) return Button::none;
        const auto held=keys.down;
        if (tick<issued || (point && !own) || (!launched && !idle)) {
            keys.cancel();
            return Button::none;
        }
        if (pending) {
            if (!point || serial==previous) return Button::none;
            pending=false;
        }
        if (held & brake) {
            if (point && !slowed && !(held & forward)) {
                slowed=true;
                return Button::slow;
            }
            return Button::none;
        }
        const auto turn=held & (left|right);
        if (turn==(left|right) || !(held & (forward|left|right))) return Button::none;
        if (!launched && !(held & forward)) return Button::none;
        const bool resume=slowed && (held & forward);
        const bool renew=(held & forward) && tick-issued>=36;
        const bool steer=turn && (turn!=last_turn || tick-issued>=36);
        if (!idle && !(point && (resume || renew || steer))) return Button::none;
        if (resume) slowed=false;
        previous=serial;
        issued=tick;
        last_turn=resume ? 0 : turn;
        const bool start=!launched;
        launched=pending=true;
        return start || resume || !turn ? Button::launch :
               turn==left ? Button::port : Button::starboard;
    }
    Button exit() {
        const bool active=keys.engaged;
        keys.cancel();
        return active ? Button::leave : Button::none;
    }
};
}
