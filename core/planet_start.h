// SPDX-License-Identifier: MIT
// Internal only. Not installed. Link exactly one trusted source at build time.
#pragma once
#include "refs/word_scope.h"
namespace mis::planet_start {
struct Sources {
    refs::PlanetWords words;
    life::Install install; // store edges only; no inline world or frame
    life::Remove remove;   // synchronous, owner thread
};
Sources verified_sources() noexcept; // called only after successful profile verification
}
