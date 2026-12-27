// SPDX-License-Identifier: MIT
#pragma once
#include "seat.h"
#include <cmath>
#include <vector>
namespace helm::passage {
struct Position {double x,y;};
struct Mouth {
    unsigned from,to;
    Position point,axis;
    double halfWidth,depth;
    bool valid() const {
        return from!=to && from!=Seat::invalid && to!=Seat::invalid &&
            halfWidth>0 && depth>0 && std::isfinite(halfWidth+depth) &&
            std::isfinite(point.x) && std::isfinite(point.y) &&
            std::isfinite(axis.x) && std::isfinite(axis.y) && (axis.x || axis.y);
    }
    Position local(Position p) const {
        const double x=p.x-point.x,y=p.y-point.y,n=std::hypot(axis.x,axis.y);
        return {(x*axis.x+y*axis.y)/n,(y*axis.x-x*axis.y)/n};
    }
};
enum class Event { outside, approach, crossed };
struct Sweep {
    bool armed=false,inside=false;
    Event step(const Mouth& m,Position before,Position now) {
        if (!m.valid()) { *this={}; return Event::outside; }
        auto a=m.local(before),b=m.local(now);
        if (!std::isfinite(a.x+a.y+b.x+b.y)) { *this={}; return Event::outside; }
        if (a.x < -m.depth) armed=true;
        if (b.x < -m.depth) {armed=true;inside=false;return Event::outside;}
        if (!armed) return Event::outside;
        if (b.x==a.x && b.y==a.y) return inside?Event::approach:Event::outside;
        auto clear=[&](){*this={};return Event::outside;};
        if (b.x<=a.x) return clear();
        auto fits=[&](double x) {
            const double y=a.y+(b.y-a.y)*((x-a.x)/(b.x-a.x));
            return std::abs(y)<m.halfWidth;
        };
        if(!inside) {
            if(a.x > -m.depth || !fits(-m.depth))return clear();
            inside=true;
        }
        if(!fits(b.x<0?b.x:0))return clear();
        if(b.x<=0)return Event::approach;
        *this={};
        return Event::crossed;
    }
};
// Freeze geometry for one continuous leg. Permission is rechecked at submission.
struct Flight {
    Seat seat{};
    struct Track { Mouth mouth; Sweep sweep; };
    std::vector<Track> gates;
    Position last{};
    int tick=-1;
    void seed(Seat s,Position p,int t,const std::vector<Mouth>& lanes,unsigned origin=Seat::invalid) {
        seat=s;last=p;tick=t;gates.clear();
        for(auto m:lanes) if(m.valid() && m.from==s.system) gates.push_back({m,{}});
        blocked=origin;
    }
    unsigned blocked=Seat::invalid;
    unsigned step(Seat s,Position p,int t,unsigned& hint) {
        hint=Seat::invalid;
        if(!seat.same(s)||t<tick||!std::isfinite(p.x+p.y)){*this={};return Seat::invalid;}
        if(t==tick)return Seat::invalid;
        unsigned to=Seat::invalid;int hits=0;
        for(auto& g:gates){
            auto& m=g.mouth;
            if(m.to==blocked){
                if(m.local(p).x < -m.depth) blocked=Seat::invalid;
                continue;
            }
            auto event=g.sweep.step(m,last,p);
            if(event==Event::approach)hint=m.to;
            if(event==Event::crossed){to=m.to;++hits;}
        }
        last=p;tick=t;
        return hits==1?to:Seat::invalid;
    }
};
}
