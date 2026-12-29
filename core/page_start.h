// SPDX-License-Identifier: MIT
#pragma once
#include "page_fill.h"
#ifdef MIS_FILM_SOURCE
#include "media/film.h"
#endif
#include "text/bind.h"
#include "media/provider.h"
namespace mis::page_start {
// Store callbacks only. All edges synchronous on the same verified owner thread.
// begin after seal; close BEFORE losing a receiver; loss after close. No synthetic ids.
using Edge=life::Edge;
using Open=bool (*)() noexcept;
using Fill=bool (*)(uint64_t serial) noexcept;
using Close=bool (*)() noexcept;
using Install=bool (*)(Edge begin,Edge loss,Open open,Fill fill,Close close) noexcept;
struct Sources {
    page_fill::Permit permit{};
    page_fill::Inspect inspect{};
    text::Direct direct{};
    media::Provider surface{};
    // Optional, synchronous per-page cleanup by the admitted publisher.
    // No world transition. The occurrence is consumed even if cleanup fails.
    bool (*retire_page)(life::Entry) noexcept{};
    Install install{};
    life::Remove remove{};
#ifdef MIS_FILM_SOURCE
    // Required only in the combined build. The delivery owns the reader
    // and its required paths, including the preloaded declaration.
    // Trusted delivery selects installed publishers before registration.
    bool pages{true}, movies{true};
    bool (*verify_pages)() noexcept{};
    files::Reader resources{};
    media::film::Check (*verify_film)(HMODULE) noexcept{};
    bool (*subscribe)() noexcept{};
    media::film::Inventory inventory{media::film::Inventory::scan};
#endif
};
bool stage_native() noexcept; // called after verify and before any service is prepared
Sources verified_sources() noexcept; // one private link input, called after profile validation
bool owns() noexcept; // provider rechecks in context before reading or installing
}
