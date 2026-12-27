// SPDX-License-Identifier: MIT
#include "../life/planet.h"
#include "../refs/word_scope.h"
#include <cassert>

int main() {
    mis::refs::PlanetWords source{};
    assert(source.accepts(2) && !source.accepts(8));
    source.kind=64;
    assert(source.accepts(64) && !source.accepts(8));
    source.ship_effects=true;
    assert(source.accepts(8) && source.accepts(64) && !source.accepts(72));
    source.kind=2;
    assert(!source.accepts(8));

    mis::lease::Planet lease;
    int local=0;
    assert(lease.begin(1));
    auto ship=lease.borrow(1,0,&local,8);
    assert(ship.kind==8 && lease.matches(ship,1,0,&local));
    assert(!lease.matches({64,ship.id},1,0,&local));
    assert(!lease.borrow(1,0,&local,64).kind);
    lease.release();
    auto fleet=lease.borrow(1,0,&local,64);
    assert(fleet.kind==64 && fleet.id!=ship.id);
    assert(!lease.matches(ship,1,0,&local));
    lease.release();
    lease.revoke();
    assert(!lease.borrow(1,0,&local,8).kind);
}
