// SPDX-License-Identifier: MIT
#pragma once
#include "../input/held.h"
#include "turn.h"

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
    TurnRamp ramp;
    mis::input::Held keys;
    bool launched=false, pending=false, slowed=false;
    // Only a synchronized effect confirms the modifier.
    bool speedPending=false;
    void speedReceipt(bool active) { slowed=active; speedPending=false; }
    unsigned previous=0;
    Button outstanding=Button::none;
    bool tapped=false;
    // Only a verified natural tail can consume this one retry.
    Button retired(bool idle, bool sameReceipt, bool sawTail, int tick) {
        if (!keys.engaged || !pending || !idle || !sameReceipt || !sawTail ||
            previous==65535 || tick<issued) return Button::none;
        const auto b=outstanding;
        const unsigned bit=b==Button::launch ? forward : b==Button::port ? left : right;
        previous=65535;
        if (!tapped && !(keys.down & bit)) {
            pending=false;
            return Button::none;
        }
        issued=tick;
        return b;
    }
    int issued=-1;
    // Retain rising edges across UI dispatch and the order acknowledgement.
    // A release stops repetition but does not erase a tap.
    unsigned taps[8]{}, count=0;
    void clear_input() { tapped=false; ramp={}; count=keys.down=0; }
    void press(unsigned bit) {
        if (count==8) {
            for (unsigned i=1;i<count;++i) taps[i-1]=taps[i];
            --count;
        }
        if (bit==forward && !launched) {
            for (unsigned i=count;i>0;--i) taps[i]=taps[i-1];
            taps[0]=bit;
            ++count;
        } else taps[count++]=bit;
    }
    unsigned pop() {
        unsigned bit=taps[0];
        for (unsigned i=1;i<count;++i) taps[i-1]=taps[i];
        --count;
        return bit;
    }
    Button sample(bool idle, bool point, bool own, unsigned serial, int tick) {
        if (!keys.engaged) return Button::none;
        if (tick<issued || (point && !own) || (!launched && !idle)) {
            clear_input();
            keys.cancel();
            return Button::none;
        }
        if (pending) {
            if (!point || serial==previous) return Button::none;
            pending=false;
        }
        if (speedPending) return Button::none;
        const auto held=keys.down;
        const auto turn=held & (left|right);
        ramp.observe((held & brake) || turn==(left|right) ? 0u : turn);
        tapped=false;
        while (count) {
            auto tap=pop();
            if (tap==brake) {
                if (!point || slowed) continue;
                return Button::slow;
            }
            if (tap==forward) {
                if (!idle && !slowed && tick-issued<36) continue;
                tapped=true;
                return issue(Button::launch,0,serial,tick);
            }
            if (launched) {
                tapped=true;
                return issue(tap==left ? Button::port : Button::starboard,tap,serial,tick);
            }
        }
        if (held & brake) {
            if (point && !slowed && !(held & forward)) {
                return Button::slow;
            }
            return Button::none;
        }
        if (turn==(left|right) || !(held & (forward|left|right))) return Button::none;
        if (!launched && !(held & forward)) return Button::none;
        const bool resume=slowed && (held & forward);
        const bool renew=(held & forward) && tick-issued>=36;
        const bool steer=turn && ramp.due(tick-issued);
        if (turn && !resume && !steer) return Button::none;
        if (!idle && !(point && (resume || renew || steer))) return Button::none;
        if (!launched || resume || !turn) return issue(Button::launch,0,serial,tick);
        return issue(turn==left ? Button::port : Button::starboard,turn,serial,tick);
    }
    Button issue(Button button,unsigned turn,unsigned serial,int tick) {
        outstanding=button;
        previous=serial;
        issued=tick;
        if (turn && ramp.direction==turn) ramp.sent();
        launched=pending=true;
        return button;
    }
    Button exit() {
        const bool active=keys.engaged;
        clear_input();
        keys.cancel();
        return active ? Button::leave : Button::none;
    }
};
}
