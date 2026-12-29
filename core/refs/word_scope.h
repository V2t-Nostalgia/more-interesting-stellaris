// SPDX-License-Identifier: MIT
#pragma once
#include "bind.h"
#include "../script/provider.h"
#include "../life/bind.h"
namespace mis::refs {
// Private, process-wide opt-in before host(). Same dispatch thread only.
// Never accept a plugin-supplied route, key list, raw id or instance.
// Supplied together by the verified host. Each enter has a matching leave,
// including nested and rejected calls. Only authorize may grant the route.
struct WordSites {
    void (*enter)(script::Origin,const void* node,const void* scope,
                  life::Entry publisher,std::string_view word) noexcept;
    void (*leave)() noexcept;
    void (*destroyed)(const void* node) noexcept;
    // Scripted localization may supply a country object instead of a raw id.
    uint32_t (*country_trigger_id)(const void* scope) noexcept{};
    explicit operator bool() const noexcept { return enter && leave && destroyed; }
};
struct PlanetWords {
    const void* (*authorize)(life::Entry,std::string_view,script::Origin,
                            std::span<const std::string_view>&) noexcept;
    const void* (*resolve)(const void* scope,uint32_t raw,uint64_t world) noexcept;
    std::optional<double> (*number)(const void* object,std::string_view) noexcept;
    WordSites sites{};
    uint32_t kind{2}; // One verified object source per host.
    bool ship_effects{}; // fleet source also validates ship effects at the site
    bool planet_sites{};
    bool accepts(uint64_t k) const noexcept { return (planet_sites && kind==64 && k==2) || k==kind || (ship_effects && kind==64 && k==8); }
};
bool prepare_words(PlanetWords) noexcept;
script::Frame word_frame() noexcept;
}
