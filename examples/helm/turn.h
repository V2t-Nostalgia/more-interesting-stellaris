// SPDX-License-Identifier: MIT
#pragma once
namespace helm {
// Accepted turn count, not keyboard autorepeat or rendered frames.
struct TurnRamp {
    unsigned direction=0, count=0;
    void observe(unsigned key) {
        if (!key || direction!=key) count=0;
        direction=key;
    }
    bool due(int elapsed) const {
        return direction && (!count || elapsed >= (count==1 ? 16 : count==2 ? 10 : 6));
    }
    void sent() { if (count<3) ++count; }
};
}
