// SPDX-License-Identifier: MIT
#include "guide.h"
#include <cassert>
#include <cstdio>
using namespace helm::passage;
int main(){
    constexpr unsigned nil=~0u;
    const helm::Seat s{1,2,2,3};
    unsigned hint;
    for(unsigned key:{helm::left,helm::right}){
        Crossing c; Guide g;
        c.flight.seed(s,{-5,0},1,{{3,4,{0,0},{1,0},1,2}});
        auto mouth=c.flight.gates[0].mouth;
        assert(fade(mouth,-5)==0&&fade(mouth,-2)==.5&&fade(mouth,0)==1);
        auto frame=[&](double x,int t,bool manual){
            auto cmd=g.update(c,{x,0},{.99,.14},manual,true);
            c.observe(s,{x,0},t,hint,true);
            if(c.requested!=nil && (manual||g.veto==c.requested))g.abort(c,c.requested);
            return cmd;
        };
        assert(frame(-3,2,false)==helm::right&&g.lane==4);
        g.corrected=true;
        assert(frame(-1,3,false)==0&&hint==4);
        helm::Control k;k.course.keys.enter(true);k.course.launched=true;
        assert(k.action(key,true,false));
        assert(frame(1,4,true)==0&&g.veto==4&&c.requested==nil);
        assert(k.course.sample(false,true,true,4,9)==(key==helm::left?helm::Button::port:helm::Button::starboard));
        k.action(key,false,false);
        frame(-3,5,false);frame(1,6,false);
        assert(g.lane==nil&&c.requested==nil);
        frame(-5,7,false);frame(-3,8,false);frame(1,9,false);
        assert(g.lane==4&&c.requested==4);
    }
    puts("PASS approach, steering wins crossing, no replay, new approach");
}
