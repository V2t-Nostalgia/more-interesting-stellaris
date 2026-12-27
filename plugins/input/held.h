// SPDX-License-Identifier: MIT
#pragma once
#include <cstdint>

namespace mis::input {
// The host maps only bound gameplay keys. Never pass text or character events.
struct Held {
    using Mask = std::uint32_t;
    Mask down = 0;
    bool engaged = false;

    void cancel() { down = 0; engaged = false; }
    void enter(bool gameplay) { cancel(); engaged = gameplay; }
    bool edge(Mask bit, bool pressed, bool repeated, bool gameplay) {
        if (!gameplay) cancel();
        if (!engaged || !bit || (bit & (bit - 1))) return false;
        if (!pressed) down &= ~bit;
        else if (!repeated) down |= bit;
        return true;
    }
};
}
