// SPDX-License-Identifier: MPL-2.0
#pragma once
#include <mis/mis.h>
#include <string_view>
namespace mis::text_source {
// Internal predicate only. The active declaration and getter must have
// independent trusted witnesses. Strings and epoch are not provenance.
using Publisher=void(*)(const mis_host*);
struct PublicRoute {
    std::string_view function, selected;
    uint64_t epoch;
    const void* definition;
    Publisher publisher;
    uint64_t registration{}; // Host receipt for this exact committed getter.
};
inline bool permits(const PublicRoute& trusted, std::string_view function,
                    std::string_view selected, uint64_t epoch, mis_ref ref,
                    const void* effective, Publisher admitted) noexcept {
    return epoch && epoch==trusted.epoch && effective && effective==trusted.definition &&
        admitted && admitted==trusted.publisher && (ref.kind==2 || ref.kind==4) &&
        ref.id!=UINT32_MAX && !function.empty() && !selected.empty() &&
        function==trusted.function && selected==trusted.selected;
}
}
