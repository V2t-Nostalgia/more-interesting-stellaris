// SPDX-License-Identifier: MIT
#pragma once
#include "course.h"
#include "seat.h"

namespace helm {
// One local owner for keyboard and other gameplay controls.
// Only the simulation grant can engage the course.
struct Control {
    Course course{};
    Request request{};
    bool ask=false, quit=false;
    bool driving() const { return course.keys.engaged; }
    bool waiting() const { return ask || request.pending; }
    void toggle() {
        if (driving()) quit=true;
        else if (!waiting()) ask=true;
    }
    bool action(unsigned bit, bool down, bool repeat) {
        return course.keys.edge(bit,down,repeat,true);
    }
    void cancel() {
        ask=quit=false;
        request.cancel();
        course.keys.cancel();
    }
    bool grant(std::uint64_t revision, Seat seat, Seat current, bool idle) {
        if (!request.accept(revision,seat,current,idle)) return false;
        course={};
        course.keys.enter(true);
        return true;
    }
};
}
