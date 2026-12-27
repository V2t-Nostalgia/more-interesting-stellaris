// SPDX-License-Identifier: MIT
#include "director.h"
#include <cassert>

struct Native {
    int restores{};
    bool valid = true;
    bool cast() { return valid; }
    bool acquire(mis_ref p, int& saved) { saved = 9; return p.id == 3; }
    bool readScene(camera::Scene&, int& saved) { return valid && saved == 9; }
    bool writeScene(const camera::Pose&, int& saved) { return valid && saved == 9; }
    bool restore(int& saved) { ++restores; return saved == 9; }
};
int main() {
    helm_movie::Viewer<int> viewer;
    Native native;
    helm_movie::Director<int, Native> d{viewer, native};
    camera::Scene scene{};
    assert(!d.begin({4,3}) && !d.begin({2,4}));
    assert(d.cast() && d.begin({2,3}));
    assert(!viewer.toggle() && !d.begin({2,3}));
    assert(d.sample(scene) && d.compose({}));
    native.valid = false;
    assert(!d.sample(scene) && !d.compose({}));
    assert(d.finish() && !d.finish() && native.restores == 1);
    native.valid = true;
    assert(viewer.toggle() && !d.cast() && !d.begin({2,3}));
    viewer.control.cancel();
    assert(d.cast() && d.begin({2,3}));
    d.discard();
    assert(!d.finish() && native.restores == 1 && viewer.can_cast());
}
