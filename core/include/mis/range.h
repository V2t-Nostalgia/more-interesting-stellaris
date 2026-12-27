// SPDX-License-Identifier: MIT
#pragma once
#include <cstdint>
namespace mis::files {
// Candidate C++ contract for the existing trusted reader binding. Not a host export.
// Open on the host thread with a catalog resource key and an empty output.
// Success transfers one read lease. Failure transfers nothing. Context is opaque.
// read(context, absolute_offset, destination, byte_count) succeeds only for an
// exact read. Discard destination on failure. Audio and video may read concurrently.
// The provider must honor each offset independently of other reads.
// After the last read, release(context) exactly once, including on parse errors.
// Do not copy ownership. Stop workers before releasing or leaving the world.
struct Range {
    void* context{};
    std::uint64_t size{};
    bool (*read)(void*,std::uint64_t,void*,std::uint32_t) noexcept{};
    void (*release)(void*) noexcept{};
};
using OpenRange=bool (*)(const char*,Range*) noexcept;
}
