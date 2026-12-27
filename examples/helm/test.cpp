// SPDX-License-Identifier: MIT
#include <initializer_list>
#include "course.h"
#include <cassert>
using namespace helm;

int main() {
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
    for (auto turn : {left,right}) {
        Course c;
        c.keys.enter(true);
        c.keys.edge(forward,true,false,true);
        assert(c.sample(true,false)==Button::launch);
        assert(c.sample(true,false)==Button::none);
        c.keys.edge(turn,true,false,true);
        assert(c.sample(false,true)==Button::none);
        c.keys.edge(forward,false,false,true);
        assert(c.sample(true,false)==(turn==left ? Button::port : Button::starboard));
        assert(c.sample(true,false)==Button::none);
        c.keys.edge(brake,true,false,true);
        assert(c.sample(false,true)==Button::slow);
        assert(c.sample(false,true)==Button::none);
        assert(c.exit()==Button::leave);
        assert(c.sample(true,false)==Button::none);
    }
    // A tap that ends before the fork cannot trigger later steering.
    Course released;
    released.keys.enter(true);
    released.keys.edge(forward,true,false,true);
    assert(released.sample(true,false)==Button::launch);
    released.keys.edge(left,true,false,true);
    assert(released.sample(false,true)==Button::none);
    released.keys.edge(left,false,false,true);
    assert(released.sample(true,false)==Button::none);
    released.keys.edge(right,true,false,true);
    released.keys.cancel();
    assert(!released.keys.down && released.sample(true,false)==Button::none);
    assert(!released.keys.edge(right,true,true,true));
    Course busy;
    busy.keys.enter(true);
    busy.keys.edge(forward,true,false,true);
    assert(busy.sample(false,true)==Button::none && !busy.keys.engaged);
}
