// SPDX-License-Identifier: MIT
#include "deck.h"
#include <cassert>
#include "../../plugins/camera/look.h"

// Exercise the complete handoff on one observer with distinct saved views.
static void panel_to_keyboard() {
    helm_movie::Viewer<float> v;
    auto& c = v.control;
    helm::Seat seat{1, 8, 13, 3};
    camera::Look look;
    float zoom = 7900;
    auto save = [&](float& old) { old = zoom; return true; };
    auto restore = [&](float& old) { zoom = old; return true; };

    // Native panel Take has already been dispatched.
    assert(helm_deck::receive(v, true, 0) && !c.ask);
    assert(c.grant(1, seat, seat, true) && v.begin_drive(save));
    zoom = 87;
    assert(c.drag(look, 120, 20));
    assert(v.toggle() && c.course.exit() == helm::Button::leave);
    c.quit = false;
    assert(v.finish_drive(restore) && zoom == 7900);
    look.reset();

    // The player has locked the fleet before filming.
    zoom = 12600;
    assert(v.begin_film(save));
    zoom = 103;
    assert(!v.toggle() && !helm_deck::receive(v, true, 2));
    assert(!c.drag(look, 100, 0) && !v.action(helm::forward, true, false));
    assert(v.finish_film(restore) && zoom == 12600);
    assert(!v.finish_film(restore));

    // F8 owns the pending request. Its short press must survive the reply.
    assert(v.toggle() && c.ask);
    c.ask = false;
    c.request.begin(2);
    assert(c.action(helm::forward, true, false));
    assert(c.action(helm::forward, false, false));
    assert(helm_deck::receive(v, true, 2));
    assert(c.grant(3, seat, seat, true) && !c.waiting());
    assert(c.course.sample(true, false, false, 65535, 100) == helm::Button::launch);
    assert(v.begin_drive(save));
    zoom = 87;
    assert(v.toggle() && c.course.exit() == helm::Button::leave);
    assert(v.finish_drive(restore) && zoom == 12600);
}

int main() {
    panel_to_keyboard();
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
