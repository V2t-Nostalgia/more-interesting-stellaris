// SPDX-License-Identifier: MIT
#include "bearing.h"
#include <cmath>
#include "course.h"
#include "control.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
using namespace helm;

int main() {
    Seat first{7,0,12,0}, second{7,17,0,0};
    assert(first.valid() && second.valid() && !Seat{}.valid());
    Control input;
    assert(!input.action(forward,true,false));
    input.toggle();
    assert(input.waiting() && !input.driving());
    input.cancel();
    input.request.begin(1);
    assert(!input.grant(2,first,second,true));
    input.request.begin(2);
    assert(input.grant(3,second,second,true));
    assert(input.action(forward,true,false));
    input.toggle();
    assert(input.quit && input.course.exit()==Button::leave);
    input.cancel();
    assert(!input.driving() && !input.waiting() && !input.course.keys.down);
    input.toggle();
    input.action(forward,true,false);
    input.action(forward,false,false);
    input.ask=false;
    input.request.begin(2);
    assert(input.grant(3,first,first,true));
    assert(input.course.sample(true,false,false,65535,0)==Button::launch);
    for (auto dir : {right,left,left}) {
        input.action(dir,true,false);
        input.action(dir,true,true);
        input.action(dir,false,false);
    }
    assert(input.course.sample(true,false,false,65535,1)==Button::none);
    assert(input.course.sample(false,true,true,0,2)==Button::starboard);
    assert(input.course.sample(false,true,true,1,4)==Button::port);
    assert(input.course.sample(false,true,true,2,6)==Button::port);
    input.action(brake,true,false);
    input.suspend(true);
    assert(!input.action(right,true,false));
    input.suspend(false);
    input.action(brake,true,true);
    assert(input.course.sample(false,true,true,3,8)==Button::none);
    input.action(brake,true,false);
    assert(input.course.sample(false,true,true,3,9)==Button::slow);
    Control tail;
    tail.course.keys.enter(true);
    tail.action(forward,true,false);
    assert(tail.course.sample(true,false,false,65535,0)==Button::launch);
    tail.action(right,true,false);
    tail.action(right,false,false);
    assert(tail.course.sample(false,true,true,7,54)==Button::starboard);
    assert(tail.course.retired(true,false,true,66)==Button::none);
    assert(tail.course.retired(false,true,true,66)==Button::none);
    assert(tail.course.retired(true,true,true,66)==Button::starboard);
    assert(tail.course.retired(true,true,true,67)==Button::none);
    Request request;
    request.begin(5);
    assert(!request.accept(5,first,first,true));
    assert(!request.accept(6,first,first,false));
    assert(!request.accept(6,first,first,true));
    request.begin(6);
    assert(!request.accept(7,first,second,true));
    request.begin(7);
    assert(request.accept(8,second,second,true));
    request.begin(8);
    request.cancel();
    assert(!request.accept(9,second,second,true));
    request.begin(9);
    assert(!request.accept(11,first,first,true));
    auto reused=second;
    reused.ship+=1u<<24;
    assert(!second.same(reused));
    reused=second;
    ++reused.world;
    assert(!second.same(reused));

    mis::input::Held h;
    assert(!h.edge(1,true,false,true));
    h.enter(true);
    assert(!h.edge(3,true,false,true));
    h.edge(1,true,true,true);
    assert(!h.down);
    h.edge(1,true,false,true);
    h.edge(2,true,false,true);
    h.edge(1,false,false,true);
    assert(h.down==2);
    h.edge(2,true,false,false);
    assert(!h.engaged && !h.down);

    assert(sector(0,0)==-1 && sector(200000,1)==-1);
    for (int a=0;a<360;++a) {
        double rad=a*3.141592653589793/180;
        assert(sector(std::llround(100000*std::cos(rad)),
                      std::llround(100000*std::sin(rad)))==((a+2)/5)%72);
    }
    Leg leg{1,5,2,2,3,100,-50};
    assert(leg.owns(leg,1,0,true,100,-50));
    assert(!leg.owns(leg,1,0,true,101,-50));
    assert(!leg.owns(leg,2,0,true,100,-50));
    assert(!leg.owns(leg,1,1,true,100,-50));
    assert(!leg.owns(leg,1,0,false,100,-50));
    auto other=leg;
    ++other.world;
    assert(!leg.matches(other));
    other=leg;
    ++other.action;
    assert(!leg.matches(other));
    Course busy;
    busy.keys.enter(true);
    assert(busy.sample(false,true,false,1,0)==Button::none && !busy.keys.engaged);
    for (int pattern=0;pattern<256;++pattern) {
        Course c;
        c.keys.enter(true);
        c.keys.edge(forward,true,false,true);
        assert(c.sample(true,false,false,65535,0)==Button::launch);
        assert(c.sample(true,false,false,65535,1)==Button::none);
        for (int i=0;i<8;++i) {
            auto turn=(pattern & (1<<i)) ? left : right;
            c.keys.edge(turn,true,false,true);
            auto button=turn==left ? Button::port : Button::starboard;
            const int tick=36*(i+1);
            assert(c.sample(false,true,true,i,tick)==button);
            assert(c.sample(false,true,true,i,tick+1)==Button::none);
            c.keys.edge(turn,false,false,true);
        }
        assert(c.sample(false,true,false,8,300)==Button::none && !c.keys.engaged);
    }
    Course c;
    c.keys.enter(true);
    assert(c.exit()==Button::leave && c.exit()==Button::none);
    c.keys.enter(true);
    c.keys.edge(forward,true,false,true);
    assert(c.sample(true,false,false,65535,0)==Button::launch);
    c.keys.edge(right,true,false,true);
    assert(c.sample(false,true,true,0,8)==Button::starboard);
    c.keys.edge(right,false,false,true);
    c.keys.edge(left,true,false,true);
    assert(c.sample(false,true,true,1,16)==Button::port);
    assert(c.sample(false,true,true,2,17)==Button::none);
    c.keys.edge(forward,false,false,true);
    c.keys.edge(brake,true,false,true);
    assert(c.sample(false,true,true,2,18)==Button::slow);
    c.keys.edge(left,false,false,true);
    c.keys.edge(brake,false,false,true);
    assert(c.sample(false,true,true,2,19)==Button::none);
    c.keys.edge(forward,true,false,true);
    // S only requests a change. The host marks a submitted speed action pending.
    assert(!c.slowed && !c.speedPending);
    Course unsubmitted=c;
    assert(unsubmitted.sample(false,true,true,2,20)==Button::none);
    assert(unsubmitted.sample(false,true,true,2,51)==Button::none);
    assert(unsubmitted.sample(false,true,true,2,52)==Button::launch && !unsubmitted.slowed);

    c.speedPending=true;
    Course waiting=c;
    assert(waiting.sample(false,true,true,2,20)==Button::none);
    assert(waiting.sample(false,true,true,2,52)==Button::none);
    assert(waiting.speedPending && !waiting.slowed);

    c.speedReceipt(true);
    assert(c.slowed && !c.speedPending);
    assert(c.sample(false,true,true,2,20)==Button::launch && c.slowed);
    c.speedPending=true; // The host submits the separate resume action.
    Course noResume=c;
    assert(noResume.sample(false,true,true,3,56)==Button::none);
    assert(noResume.slowed && noResume.speedPending && !noResume.pending);
    c.speedReceipt(false);
    assert(!c.slowed && !c.speedPending && c.pending);
    assert(c.sample(false,true,true,2,21)==Button::none);
    assert(c.sample(false,true,true,3,55)==Button::none);
    assert(c.sample(false,true,true,3,56)==Button::launch);
    assert(c.exit()==Button::leave && !c.keys.engaged);
    std::puts("PASS helm: S/W with and without speed receipts, 36-tick renewal");
}
