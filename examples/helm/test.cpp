// SPDX-License-Identifier: MIT
#include "bearing.h"
#include <cmath>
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

    assert(sector(0,0)==-1 && sector(200000,1)==-1);
    for (int a=0;a<360;++a) {
        double rad=a*3.141592653589793/180;
        assert(sector(std::llround(100000*std::cos(rad)),
                      std::llround(100000*std::sin(rad)))==((a+7)/15)%24);
    }
    Course busy;
    busy.keys.enter(true);
    busy.keys.edge(forward,true,false,true);
    assert(busy.sample(false,true)==Button::none && !busy.keys.engaged);
    for (int pattern=0;pattern<256;++pattern) {
        Course c;
        c.keys.enter(true);
        c.keys.edge(forward,true,false,true);
        assert(c.sample(true,false)==Button::launch);
        for (int i=0;i<8;++i) {
            const auto turn=(pattern & (1<<i)) ? left : right;
            c.keys.edge(turn,true,false,true);
            for (int repeat=0;repeat<2;++repeat) {
                assert(c.sample(true,false)==Button::none);
                assert(c.sample(false,true)==Button::none);
                assert(c.sample(true,false)==(turn==left ? Button::port : Button::starboard));
            }
            c.keys.edge(turn,false,false,true);
        }
        c.keys.edge(forward,false,false,true);
        assert(c.sample(false,true)==Button::none);
        assert(c.sample(true,false)==Button::none);
        c.keys.edge(brake,true,false,true);
        assert(c.sample(false,true)==Button::slow);
        assert(c.sample(false,true)==Button::none);
        assert(c.exit()==Button::leave);
        assert(!c.keys.engaged && !c.keys.down);
        assert(c.sample(true,false)==Button::none);
    }
}
