// SPDX-License-Identifier: MIT
// Internal only. Not installed. Link exactly one trusted source at build time.
#pragma once
#include "refs/word_scope.h"
#include "words.h"
namespace mis::planet_start {
struct Sources {
    refs::PlanetWords words;
    life::Install install; // store edges only; no inline world or frame
    life::Remove remove;   // synchronous, owner thread
    // Optional, immutable delivery for this verified source. Host lifetime.
    const wchar_t* publisher{};
    std::span<const Expected> expected{};
};
Sources verified_sources() noexcept; // called only after successful profile verification
}
