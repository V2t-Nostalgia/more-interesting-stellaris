// SPDX-License-Identifier: MIT
#pragma once
#include "../helm_movie/viewer.h"

namespace helm_deck {
// On a local native Take, arm the same request as F8 without replaying Take.
// Call immediately before the existing validated Take handler updates revision.
template<class Snapshot>
bool receive(helm_movie::Viewer<Snapshot>& viewer, bool ready, std::uint64_t revision) {
    auto& control = viewer.control;
    if (control.request.pending) return !viewer.filming() && !control.driving();
    if (!ready || !viewer.can_cast() || !viewer.toggle()) return false;
    control.ask = false;
    control.request.begin(revision);
    return true;
}
}
