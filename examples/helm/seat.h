// SPDX-License-Identifier: MIT
#pragma once
#include <cstdint>

namespace helm {
// Published only by the simulation effect on the selected fleet's sole ship.
// A local request cannot supply a target or decide eligibility.
struct Seat {
    using Id=std::uint32_t;
    static constexpr Id invalid=~Id{0};
    std::uint64_t world{};
    Id fleet=invalid,ship=invalid,system=invalid;
    bool valid() const {
        return world && fleet!=invalid && ship!=invalid && system!=invalid;
    }
    bool same(const Seat& b) const {
        return valid() && world==b.world && fleet==b.fleet &&
               ship==b.ship && system==b.system;
    }
};
struct Request {
    bool pending{};
    std::uint64_t seen{};
    void begin(std::uint64_t revision) { seen=revision; pending=true; }
    void cancel() { pending=false; }
    bool accept(std::uint64_t revision,const Seat& grant,const Seat& current,bool idle) {
        if (!pending || revision==seen) return false;
        cancel();
        return revision==seen+1 && idle && grant.same(current);
    }
};
}
