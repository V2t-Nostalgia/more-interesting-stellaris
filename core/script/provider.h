// SPDX-License-Identifier: MIT
#pragma once
#include "bind.h"
#include <span>
#include <vector>
namespace mis::script {
// Core-private only. Routes are stable admitted call sites, never plugin arguments.
enum class Origin { none, loading, sync_trigger, sync_effect, presentation };
struct Frame {
    Origin origin{};
    const void* route{};
    uint64_t world{};
    mis_ref subject{};
    uintptr_t publisher{};
    uint64_t instance{};
};
struct Declaration { const void* route; mis_script script; };
// symbol must be a pinned, verified immutable native string, not a block argument.
struct Action { const void* route; const char* symbol; uint32_t kind; };
// The engine may parse further synchronized blocks while compiling a body.
struct Expansion {
    const void* parent{};
    std::vector<Declaration> children;
};
struct Services {
    Frame (*current)() noexcept;
    bool (*alive)(mis_ref,uint64_t) noexcept;
    void* (*compile)(const mis_script&) noexcept;
    void (*drop)(void*) noexcept;
    bool (*test)(mis_ref,void*) noexcept;
    void (*run)(mis_ref,void*) noexcept;
    // Resolves only a declared native on_action. Token borrowed until database reset.
    const void* (*resolve)(const char*,uint32_t) noexcept;
    void (*fire)(const void*,mis_ref) noexcept;
    // Core diagnostic sink, never caller-supplied text.
    void (*reject)(const char*) noexcept;
    // Required for deferred scenes. Resolve to a full generation-tagged id.
    uint32_t (*identity)(mis_ref) noexcept{};
    Expansion* expansion{};
};
// Wrap every local/frame/reply boundary, even when entered from a sync callback.
class LocalOnly final {
public:
    LocalOnly() noexcept;
    ~LocalOnly();
    LocalOnly(const LocalOnly&)=delete;
    LocalOnly& operator=(const LocalOnly&)=delete;
};
// Process game thread only. prepare before host construction, seal after admission.
// Before replacing a database, reset while its provider is still valid.
bool prepare(Services,std::span<const Declaration>,std::span<const Action>) noexcept;
bool seal() noexcept;
// Host-only scene commands. Use the full generation-tagged game id after
// resolving the current borrow. Never persist a call pointer or borrow id.
bool arm_scene() noexcept;
const void* take_scene() noexcept;
void forget_scene(const void* route) noexcept;
bool begin_world(uint64_t serial) noexcept;
bool end_world() noexcept;
bool reset() noexcept;
}
