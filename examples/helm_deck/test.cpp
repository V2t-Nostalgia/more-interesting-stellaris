// SPDX-License-Identifier: MIT
#include "deck.h"
#include <cassert>

int main() {
    helm_movie::Viewer<float> v;
    auto& c = v.control;
    helm::Seat ship{1, 2, 2, 3};
    assert(!helm_deck::receive(v, false, 0));
    assert(v.begin_film([](float&) { return true; }));
    assert(!helm_deck::receive(v, true, 0) && !v.toggle());
    v.discard_film();
    assert(helm_deck::receive(v, true, 0));
    assert(!c.ask && c.request.pending && !c.driving());
    assert(!c.grant(1, ship, ship, false));
    assert(helm_deck::receive(v, true, 1));
    assert(c.grant(2, ship, ship, true));
    assert(!helm_deck::receive(v, true, 2) && !v.can_cast());
    c.suspend(true);
    assert(!c.action(1, true, false));
    c.cancel();
    assert(v.toggle() && c.ask);
    c.ask = false;
    c.request.begin(2);
    assert(helm_deck::receive(v, false, 2));
    assert(c.grant(3, ship, ship, true));
    assert(v.toggle() && c.quit);
}
