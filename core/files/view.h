/* SPDX-License-Identifier: MIT */
#pragma once
#include <span>
#include <string_view>
namespace mis::files {
// Internal only. Immutable, checked winners from a single completed Mod view.
// Never supply physical names. Data is copied before returning.
struct Resource { std::string_view path, bytes, work{}; };
// Optional trusted read mapping. Empty denies access. Returned names must
// remain valid through lookup. Mapped snapshots do not expose listings.
using ReadPath = std::string_view (*)(std::string_view) noexcept;
bool prepare(std::span<const Resource> winners, ReadPath map_path=nullptr);
void stop() noexcept;

// Checked read-only operations on the existing game view. Only pass trusted
// directories whose entries are confined to Mod resources.
struct Reader {
    char** (*enumerate)(const char*);
    void (*release)(void*);
    int (*directory)(const char*);
    void* (*open)(const char*);
    long long (*length)(void*);
    long long (*read)(void*, void*, unsigned long long);
    int (*close)(void*);
    // A delivery can require the exact mounted bytes to match its reviewed input.
    bool (*accept)(std::string_view,std::string_view){};
    // Additional exact paths to include without enumerating their parent.
    // The delivery owns these names for the lifetime of the reader.
    std::span<const std::string_view> required{};
    // Return an owned synchronous read handle to a digest-checked immutable file.
    // Capture also compares every byte with the authorized mounted winner.
    void* (*film)(std::string_view){};
    bool (*ranged)(std::string_view){};
    // Optional mounted Mod origin for diagnostics, borrowed until the next reader call.
    const char* (*origin)(const char*){};
    std::string_view work{}; // Single-Mod reader, including invalid input paths.
};
#ifdef MIS_FILM_SOURCE
// Reserve read-only slots before the mounted view exists. Reads still
// require a successful capture on the owner thread.
bool defer_capture() noexcept;
#endif
bool capture(Reader, std::span<const std::string_view> directories);
}

