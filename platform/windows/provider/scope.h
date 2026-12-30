// SPDX-License-Identifier: MPL-2.0
#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace mis::effect_scope {

struct EffectScopeOffsets {
    uint32_t off_scope_cached_ptr         = 0x1c;
    uint32_t off_scope_vtable_is_valid    = 0x38;
};

inline constexpr EffectScopeOffsets Build462Offsets() noexcept {
    return EffectScopeOffsets{};
}

struct CEventScope;
using FnScopeIsValid     = bool(__fastcall*)(const CEventScope* scope);
namespace detail {

template <typename T>
inline T ReadUnaligned(const void* base, std::size_t offset) noexcept {
    T out{};
    std::memcpy(&out, static_cast<const uint8_t*>(base) + offset, sizeof(T));
    return out;
}

inline bool CallScopeIsValid(const CEventScope* scope, uint32_t off_vtable_is_valid) noexcept {
    const auto* vtable = ReadUnaligned<const uint8_t*>(scope, 0);
    if (!vtable) {
        return false;
    }
    auto fn = ReadUnaligned<FnScopeIsValid>(vtable, off_vtable_is_valid);
    return fn ? fn(scope) : false;
}

}
}
