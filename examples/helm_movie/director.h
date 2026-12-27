// SPDX-License-Identifier: MIT
#pragma once
#include "viewer.h"
#include "../../plugins/camera/port.h"

namespace helm_movie {
// Local, owner thread only. Native validates the active subjects at every step.
template<class Snapshot, class Native>
struct Director {
    Viewer<Snapshot>& viewer;
    Native& native;
    bool cast() { return viewer.can_cast() && native.cast(); }
    bool begin(mis_ref p) {
        return p.kind == 2 && p.id != UINT32_MAX &&
            viewer.begin_film([&](Snapshot& s) { return native.acquire(p, s); });
    }
    bool sample(camera::Scene& scene) {
        return viewer.film([&](Snapshot& s) { return native.readScene(scene, s); });
    }
    bool compose(const camera::Pose& pose) {
        return viewer.film([&](Snapshot& s) { return native.writeScene(pose, s); });
    }
    bool finish() {
        return viewer.finish_film([&](Snapshot& s) { return native.restore(s); });
    }
    void discard() { viewer.discard_film(); }
};
}
