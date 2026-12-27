// SPDX-License-Identifier: MIT
#pragma once
#include <cstdint>

namespace helm {
// Published only by the simulation effect on the selected fleet's chosen member.
// A local request cannot supply a target or decide eligibility.
struct Seat {
    using Id=std::uint32_t;
    static constexpr Id invalid=~Id{0};
    std::uint64_t world{};
    Id fleet=invalid,ship=invalid,system=invalid;
    bool valid() const {
        return world && fleet!=invalid && ship!=invalid && system!=invalid;
    }
    // Only for arrival after independent destination and authority checks.
    // Never use this as a substitute for same() on local orders.
    bool arrived(const Seat& b, Id destination) const {
        return valid() && b.valid() && world==b.world && fleet==b.fleet &&
               ship==b.ship && system!=destination && b.system==destination;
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
