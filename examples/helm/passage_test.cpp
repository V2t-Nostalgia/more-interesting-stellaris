// SPDX-License-Identifier: MIT
#include "passage.h"
#include <cassert>
#include <cstdio>
using namespace helm::passage;
int main(){
    constexpr unsigned nil=~0u;
    const helm::Seat a{1,0,0,4};
    const Mouth m{4,9,{0,0},{1,0},1,2};
    int n=0;
    auto check=[&](std::initializer_list<Position> path,int expected){
        Flight f;int count=0,t=0;unsigned hint;
        for(auto v:path){
            if(!t)f.seed(a,v,0,{m});
            else if(f.step(a,v,t,hint)==9)++count;
            ++t;
        }
        assert(count==expected);++n;
    };
    check({{-3,0},{-1,0},{0,0},{0,0}},0);
    check({{-3,0},{-1,0},{-1,1},{2,1}},0);
    check({{-4,1},{4,1}},0);
    check({{-4,2},{-1,2},{-1,-2},{2,0}},0);
    check({{-4,0},{-1,0},{-1.2,0},{1,0}},0);
    check({{-1,0},{1,0},{-.2,0},{.2,0}},0);
    check({{3,0},{-3,0}},0);
    check({{-100,0},{100,0}},1);
    check({{-3,0},{-2,0},{-1,0},{0,0},{1,0},{-1,0},{1,0}},1);
    check({{-3,0},{2,0},{-3,0},{2,0}},2);
    check({{-3,0},{-1,0},{-3,0},{1,0}},1);
    check({{-3,0},{-1,0},{0,0},{-.1,0},{.1,0}},0);
    Flight f;unsigned h;
    f.seed(a,{-3,0},0,{m},9);
    assert(f.step(a,{3,0},1,h)==nil);
    assert(f.step(a,{-3,0},2,h)==nil);
    assert(f.step(a,{-1,0},3,h)==nil&&h==9);
    assert(f.step(a,{1,0},4,h)==9);
    f.seed(a,{-3,0},0,{m,m});assert(f.step(a,{3,0},1,h)==nil);
    f.seed(a,{-3,0},0,{m});assert(f.step({1,2,0,4},{3,0},2,h)==nil);
    f.seed(a,{-3,0},1,{m});assert(f.step(a,{3,0},0,h)==nil);
    f.seed(a,{-3,0},0,{m});assert(f.step(a,{3,0},0,h)==nil);
    for(int i=0;i<360;i++){
        double x=std::cos(i),y=std::sin(i);
        Mouth rotated{4,9,{0,0},{x,y},1,2};
        f.seed(a,{-10*x,-10*y},0,{rotated});assert(f.step(a,{10*x,10*y},1,h)==9);
    }
    printf("PASS %d paths + lockout, ambiguous, identity, tick and 360 orientations\n",n);
}
