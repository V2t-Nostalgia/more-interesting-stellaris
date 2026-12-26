// SPDX-License-Identifier: MPL-2.0
#pragma once
#include "bind.h"
#include "../script/provider.h"
#include "../life/bind.h"
namespace mis::refs {
// Private, process-wide opt-in before host(). Same dispatch thread only.
// Never accept a plugin-supplied route, key list, raw id or instance.
struct PlanetWords {
    const void* (*authorize)(life::Entry,std::string_view,script::Origin,
                            std::span<const std::string_view>&) noexcept;
    const void* (*resolve)(const void* scope,uint32_t raw,uint64_t world) noexcept;
    std::optional<double> (*number)(const void* object,std::string_view) noexcept;
};
bool prepare_words(PlanetWords) noexcept;
script::Frame word_frame() noexcept;
}
