// SPDX-License-Identifier: MIT
#include "viewer.h"
#include "../helm/module.h"
#include "../helm_deck/deck.h"
#include <cassert>

namespace {
using Viewer = helm_movie::Viewer<float>;
struct View {
    Viewer& v;
    float zoom = 7900;
    int restores = 0;
    bool current(std::uint64_t w) { return w == 1; }
    bool owned_visible(unsigned id) { return id == 42; }
    bool begin_ship(unsigned, float d) {
        return v.begin_drive([&](float& old) { old = zoom; zoom = d; return true; });
    }
    bool following(unsigned) { return v.riding(); }
    bool bow(unsigned, float& x, float& z) { x = 0; z = 1; return true; }
    bool orient(float, float, float d) { return v.riding() && d == zoom; }
    void finish() {
        assert(v.finish_drive([&](float& old) { zoom = old; ++restores; return true; }));
    }
    void discard() { v.discard_drive(); }
};
}
int main() {
    helm::module::Driver driver;
    Viewer v{driver.control};
    assert(&v.control == &driver.control);
    View view{v};
    helm::Seat s{1, 5, 42, 3};
    auto frame = [&]{ v.update(view, {s.world, s.ship}, 87, .30f); };
    auto start = [&]{
        assert(helm_deck::receive(v, true, 4));
        assert(driver.control.waiting() && !v.can_cast() && !v.control.driving());
        assert(driver.control.grant(5, s, s, true));
        frame();
        assert(v.riding() && view.zoom == 87);
        assert(v.action(helm::forward, true, false));
        assert(!v.begin_film([](float&){ return true; }));
    };
    auto stop = [&]{
        v.control.cancel();
        assert(!v.can_cast());
        frame();
        assert(v.can_cast());
    };
    start();
    stop();
    assert(view.zoom == 7900);
    view.zoom = 6000;
    assert(v.begin_film([&](float& old){ old = view.zoom; return true; }));
    assert(!v.toggle() && !driver.control.waiting());
    assert(!helm_deck::receive(v, true, 5));
    assert(!driver.control.waiting() && !driver.control.driving());
    assert(v.film([&](float&){ view.zoom = 103; return true; }));
    v.discard_drive();
    assert(v.finish_film([&](float& old){ view.zoom = old; return true; }));
    assert(view.zoom == 6000);
    start();
    stop();
    assert(view.restores == 2 && view.zoom == 6000);
}
