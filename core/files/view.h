/* SPDX-License-Identifier: MPL-2.0 */
#pragma once
#include <span>
#include <string_view>
namespace mis::files {
// Internal only. Immutable, checked winners from a single completed Mod view.
// Never supply physical names. Data is copied before returning.
struct Resource { std::string_view path, bytes; };
bool prepare(std::span<const Resource> winners);
void stop() noexcept;

// Checked read-only operations on the existing game view. Only pass trusted
// directories whose entries are confined to Mod resources (no links).
struct Reader {
    char** (*enumerate)(const char*);
    void (*release)(void*);
    int (*directory)(const char*);
    void* (*open)(const char*);
    long long (*length)(void*);
    long long (*read)(void*, void*, unsigned long long);
    int (*close)(void*);
};
bool capture(Reader, std::span<const std::string_view> directories);
}

