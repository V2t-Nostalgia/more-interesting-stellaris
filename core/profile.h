// SPDX-License-Identifier: MPL-2.0
#pragma once
#include <cstdint>
#include <filesystem>

namespace mis {
using Slot = void*;
using Load = uintptr_t (*)(void*, uintptr_t, uintptr_t, uintptr_t);
using Create = void* (*)(void*);
using Register = void (*)(void*, uint32_t, void*);

struct Engine {
    Slot* template_table;
    Load template_load;
    Slot* effect_table;
    Slot* trigger_table;
    Create effect_create, trigger_create;
    void** effect_db;
    void** trigger_db;
    Register effect_register, trigger_register;
    void* (*allocate)(size_t);
    Slot factory_drop;
    uint32_t (*token)(void*, bool);
    void* (*string_init)(void*, const char*);
    void (*string_drop)(void*);
    void (*read_block)(void*, void*, uint64_t);
    void* (*location)(void*, void*);
    void (*log)(const void*, const char*, ...);
    Slot validate_trigger;
    size_t reader_key, reader_value, effect_flag;
};

Engine verify(const std::filesystem::path& executable);
inline Engine engine{};
}
