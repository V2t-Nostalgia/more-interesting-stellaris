// SPDX-License-Identifier: MIT
#pragma once
#include <algorithm>
#include "crossing.h"
#include "bearing.h"
namespace helm::passage {
// Approach runs from one author-supplied chord before the gate to its exit.
// A helm edge wins over both correction and commitment in the same update.
inline double fade(const Mouth& mouth,double along){
    if(!(mouth.depth>0))return 0;
    return std::clamp(1+along/(mouth.depth+mouth.depth),0.,1.);
}
struct Guide {
    unsigned lane=Seat::invalid,veto=Seat::invalid;
    bool corrected=false;
    void abort(Crossing& c,unsigned to) {
        if(to==Seat::invalid)return;
        veto=to;lane=Seat::invalid;corrected=false;c.requested=Seat::invalid;
        for(auto& g:c.flight.gates)if(g.mouth.to==to)g.sweep={};
    }
    unsigned update(Crossing& c,Position now,Position bow,bool turn,bool manualAllowed) {
        const auto none=Seat::invalid;
        unsigned choose=none;
        for(auto& g:c.flight.gates) {
            const auto& m=g.mouth;
            auto a=m.local(c.flight.last),b=m.local(now);
            if(m.to==veto){
                if(b.x < -m.depth-m.depth)veto=none;
                else continue;
            }
            if(c.flight.blocked==m.to)continue;
            const double dx=b.x-a.x,dy=b.y-a.y;
            const bool approach=b.x>=-m.depth-m.depth && b.x<=0 && std::abs(b.y)<m.depth;
            if(turn && (approach||m.to==lane||c.requested==m.to)){
                abort(c,m.to);return 0;
            }
            if(m.to==lane) {
                if(dx<0||std::abs(b.y)>=m.depth){abort(c,m.to);return 0;}
                choose=lane;break;
            }
            if(!manualAllowed||dx<=0||!approach||a.x>=-m.depth)continue;
            if(std::abs(a.y-a.x*dy/dx)>=m.depth)continue;
            if(choose!=none)return 0;
            choose=m.to;
        }
        if(turn||choose==none)return 0;
        lane=choose;
        for(auto& g:c.flight.gates)if(g.mouth.to==lane){
            auto m=g.mouth;
            if(corrected || m.local(now).x>=0)return 0;
            double x=m.point.x-now.x,y=m.point.y-now.y,mag=std::hypot(x,y);
            if(!(mag>0))return 0;
            int aim=sector(std::llround(x/mag*100000),std::llround(y/mag*100000));
            int facing=sector(std::llround(bow.x*100000),std::llround(bow.y*100000));
            if(aim<0||facing<0||aim==facing)return 0;
            return (aim-facing+72)%72<36?left:right;
        }
        return 0;
    }
};
}
