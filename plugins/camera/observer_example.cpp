// SPDX-License-Identifier: MIT
// Standalone C++20 example. Compile separately with assertions enabled.
#include "observer.h"
#include <cassert>

namespace {
struct Snapshot { int original{}; };
using Observer = camera::Observer<Snapshot>;

struct Viewer {
    Observer camera;
    Observer::Ticket drive, director;
    int zoom = 800;
    int captures{}, restores{};

    // Called from View::begin_ship for driving or port::begin for filming.
    bool begin(Observer::Ticket& t, int first) {
        return camera.begin(t, [&](Snapshot& s) {
            if (first <= 0) return false;
            ++captures;
            s.original = zoom;
            zoom = first;
            return true;
        });
    }
    bool pose(Observer::Ticket t, int distance) {
        return camera.use(t, [&](Snapshot&) {
            zoom = distance;
            return true;
        });
    }
    bool finish(Observer::Ticket t) {
        return camera.finish(t, [&](Snapshot& s) {
            ++restores;
            zoom = s.original;
            return true;
        });
    }
};
}

int main() {
    Viewer v;
    assert(!v.begin(v.director, 0));
    assert(v.begin(v.drive, 87));
    auto stale = v.drive;
    assert(!v.begin(v.director, 320));
    assert(!v.finish(v.director) && !v.camera.discard(v.director));
    assert(v.zoom == 87 && v.finish(v.drive) && v.zoom == 800);
    v.zoom = 900; // Player changes the view between owners.
    assert(v.begin(v.director, 320));
    assert(!v.begin(v.drive, 87) && !v.pose(stale, 10));
    assert(v.pose(v.director, 160));
    assert(v.finish(v.director) && v.zoom == 900);
    assert(v.begin(v.drive, 87));
    assert(!v.finish(stale) && !v.camera.discard(stale));
    assert(v.finish(v.drive) && !v.finish(v.drive));
    assert(v.captures == 3 && v.restores == 3 && v.zoom == 900);

    assert(v.begin(v.drive, 87));
    assert(!v.camera.finish(v.drive, [&](Snapshot&) {
        assert(!v.begin(v.director, 320)); // No reentry during restore.
        return false;
    }));
    assert(v.begin(v.director, 320)); // Restore failure still releases.
    assert(v.camera.discard(v.director)); // Expired world, no native calls.
    assert(v.restores == 3 && !v.finish(v.director));
    assert(v.begin(v.drive, 87));
    Viewer other;
    assert(other.begin(other.drive, 87));
    assert(!other.finish(v.drive));
    assert(other.finish(other.drive) && v.finish(v.drive));
}
