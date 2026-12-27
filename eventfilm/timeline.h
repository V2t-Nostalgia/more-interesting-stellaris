// SPDX-License-Identifier: MPL-2.0
#pragma once
#include <algorithm>
#include <cstdint>
#include <vector>
namespace media39 {
struct Timeline {
    using Tick=std::uint64_t;
    std::vector<Tick> ticks; // sample starts plus exclusive end
    Tick duration() const {return ticks.back();}
    Tick count() const {return ticks.size()-1;}
    Tick frame(Tick played) const {
        auto it=std::upper_bound(ticks.begin(),ticks.end(),played%duration());
        return played/duration()*count()+Tick(it-ticks.begin()-1);
    }
    Tick pts_us(Tick ordinal) const {
        Tick t=ordinal/count()*duration()+ticks[ordinal%count()];
        return t/48*1000+t%48*1000/48;
    }
};
}
