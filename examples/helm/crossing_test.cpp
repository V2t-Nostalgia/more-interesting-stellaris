// SPDX-License-Identifier: MIT
#include "crossing.h"
#include <cassert>
#include <cstdio>
using namespace helm::passage;
int main(){
    const helm::Seat a{2,7,4,3},b{2,7,4,6};
    Crossing c;unsigned hint=0;int calls=0;
    auto port=[&](auto& trip,auto seat,unsigned to){
        assert(to==6 && seat.same(a));
        if(++calls==1)return false;
        trip={seat,to,lane49::State::pending};
        return true;
    };
    c.flight.seed(a,{-4,0},0,{{3,6,{0,0},{1,0},1,2}});
    c.observe(a,{2,0},1,hint,true);
    assert(!c.dispatch(a,port)&&calls==1);
    c.observe(a,{-.2,0},2,hint,true);
    c.observe(a,{1,0},3,hint,true);
    assert(!c.dispatch(a,port)&&calls==1);
    c.observe(a,{-3,0},4,hint,true);
    c.observe(a,{-1,0},5,hint,true);
    assert(hint==6&&!c.dispatch(a,port));
    c.observe(a,{1,0},6,hint,true);
    assert(c.dispatch(a,port)&&!c.dispatch(a,port)&&calls==2);
    helm::Control k;k.course.keys.enter(true);k.action(helm::forward,true,false);
    for(auto state:{lane49::State::pending,lane49::State::accepted,lane49::State::transit}){
        c.trip.state=state;assert(!c.arriving(b)&&!c.resume(k,b,true));
    }
    c.trip.state=lane49::State::arrived;
    assert(!c.arriving(a)&&!c.arriving({2,7,5,6})&&!c.arriving({3,7,4,6})&&!c.arriving({2,8,4,6}));
    assert(c.arriving(b)&&!c.resume(k,b,true));
    c.attachedAtDestination();c.trip.tail=true;
    assert(!c.resume(k,b,true));
    for(auto side:{helm::left,helm::right}){
        auto test=c;auto input=k;
        const helm::Leg receipt{2,22,7,4,6,0,0};
        assert(!test.continueTail(input,b,receipt,7));
        test.trip.serial=23;
        assert(!test.continueTail(input,a,receipt,7));
        auto wrong=receipt;wrong.ship++;
        assert(!test.continueTail(input,b,wrong,7));
        auto suspended=k;suspended.suspended=true;
        assert(!test.continueTail(suspended,b,receipt,7));
        assert(test.continueTail(input,b,receipt,7));
        assert(!input.course.keys.down&&!input.course.count&&input.active());
        assert(input.course.sample(false,true,true,23,7)==helm::Button::none);
        input.action(side,true,false);input.action(side,false,false);
        assert(input.course.sample(false,true,true,23,7)==
            (side==helm::left?helm::Button::port:helm::Button::starboard));
        assert(!test.continueTail(input,b,receipt,7));
    }
    c.trip.tail=false;assert(!c.resume(k,b,false)&&c.resume(k,b,true));
    assert(k.active()&&k.course.keys.down==helm::forward&&!k.course.count&&!c.trip.seat.valid()&&c.returnFrom==3);
    puts("PASS one dispatch, refusal, return, pending, tail, continuity");
}
