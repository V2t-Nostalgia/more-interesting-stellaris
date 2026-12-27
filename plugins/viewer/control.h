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
    bool ask=false, quit=false, suspended=false;
    // Physical keys claimed by this control, independent of the throttle
    // direction. A native press keeps its release across a resume.
    unsigned captured=0;
    void suspend(bool stop) {
        if (stop) { captured=0; course.clear_input(); }
        suspended=stop;
    }
    bool driving() const { return course.keys.engaged; }
    bool active() const { return driving() && !suspended && !quit; }
    // The same local observer receives mouse or a unified control surface.
    template<class Look> bool drag(Look& view,float dx,float dy) const {
        if (!active()) return false;
        view.drag(dx,dy);
        return true;
    }
    template<class Look> bool wheel(Look& view,float steps) const {
        if (!active()) return false;
        view.wheel(steps);
        return true;
    }
    template<class Look> bool home(Look& view,std::uint64_t ms) const {
        if (!active()) return false;
        view.home(ms);
        return true;
    }
    bool waiting() const { return ask || request.pending; }
    void toggle() {
        captured=0;
        if (driving()) { quit=true; course.clear_input(); }
        else if (!waiting()) { course={}; ask=true; }
    }
    bool action(unsigned bit, bool down, bool repeat) {
        if (suspended || quit || (!waiting() && !driving()) ||
            !bit || bit>right || (bit & (bit-1))) return false;
        if ((!down || repeat) && !(captured & bit)) return false;
        if (down) captured |= bit;
        else captured &= ~bit;
        auto& held=course.keys.down;
        if (!down) {
            held &= ~bit;
            if (bit==left || bit==right) course.ramp.observe(0);
        }
        else if (!repeat && !(held & bit)) {
            if (bit==brake) held &= ~forward;
            if (bit==forward) held &= ~brake;
            held |= bit;
            course.press(bit);
        }
        return true;
    }
    void cancel() {
        captured=0;
        ask=quit=suspended=false;
        course.clear_input();
        request.cancel();
        course.keys.cancel();
    }
    bool grant(std::uint64_t revision, Seat seat, Seat current, bool idle) {
        if (!request.accept(revision,seat,current,idle)) return false;
        course.keys.engaged=true;
        return true;
    }
};
}
