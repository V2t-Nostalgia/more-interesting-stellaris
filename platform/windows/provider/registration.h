// SPDX-License-Identifier: MPL-2.0
#pragma once
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace camsdk::effect_reg {

inline constexpr size_t kCEffectVtableSlots = 30;
inline constexpr size_t kSecondaryVtableSlots = 4;
inline constexpr size_t kCEffectFactorySize = 0x10;

struct ResolvedRvas {
    uintptr_t effect_db_pinstance;
    uintptr_t effect_db_register;
    uintptr_t effect_factory_dtor;
    uintptr_t effect_ctor;
    uintptr_t effect_dtor;
    uintptr_t effect_base_vtable0;
    uintptr_t effect_base_vtable1;
    uintptr_t bool_effect_read_slot1;
    uintptr_t bool_effect_read_value_slot3;
    uintptr_t lexer_create_dynamic_token;
    uintptr_t cstring_ctor_cstr;
    uintptr_t cstring_dtor;
    uintptr_t op_new;
    uintptr_t op_delete_sized;
};

inline constexpr ResolvedRvas kStellaris462Rvas = {
    /* effect_db_pinstance          */ 0x3398C08,
    /* effect_db_register           */ 0x043D000,
    /* effect_factory_dtor          */ 0x03DFAF0,
    /* effect_ctor                  */ 0x043DCA0,
    /* effect_dtor                  */ 0x043DD80,
    /* effect_base_vtable0          */ 0x255F4C0,
    /* effect_base_vtable1          */ 0x2532C10,
    /* bool_effect_read_slot1       */ 0x1856DB0,
    /* bool_effect_read_value_slot3 */ 0x1858540,
    /* lexer_create_dynamic_token   */ 0x1D7B060,
    /* cstring_ctor_cstr            */ 0x01740C0,
    /* cstring_dtor                 */ 0x0174470,
    /* op_new                       */ 0x21ECDA0,
    /* op_delete_sized              */ 0x21ECDDC,
};

struct alignas(8) PdxString {
    uint32_t flags;
    uint32_t pad;
    void*    reserved;
    union {
        char  sso[16];
        char* heap_ptr;
    } data;
    uint64_t size;
    uint64_t capacity;
};
static_assert(sizeof(PdxString) == 0x30, "PdxString size mismatch");

struct EffectFactory {
    void* const* vtable;
    const char*  documentation;
};
static_assert(sizeof(EffectFactory) == kCEffectFactorySize, "EffectFactory size mismatch");

struct EventScopeHeader {
    void*    vtable;
    uint64_t scope_type;
    uint32_t object_id;
};
static_assert(offsetof(EventScopeHeader, scope_type) == 0x08, "EventScope::scope_type offset mismatch");
static_assert(offsetof(EventScopeHeader, object_id) == 0x10, "EventScope::object_id offset mismatch");
}
