// SPDX-License-Identifier: MIT
#pragma once
#include <mis/mis.h>
namespace mis::life {
void bind(mis_host&);
using Entry = void (*)(const mis_host*);
using Edge = bool (*)(uint64_t) noexcept;
using Frame = bool (*)(uint64_t,uint64_t) noexcept;
// Private owner-thread subscription. Failed installation must leave no sources.
// On success remove() synchronously drains the source. Null frames = worlds only.
using Install = bool (*)(Edge ready, Edge before_loss, Frame frame) noexcept;
using Remove = void (*)() noexcept;
// Synchronous acknowledgement. False retains old dependencies; retry outside callbacks.
using Withdraw = bool (*)(uint64_t) noexcept;
#ifdef MIS_NO_LIFE
inline constexpr bool retiring() noexcept { return false; }
inline constexpr bool fenced() noexcept { return false; }
#else
bool retiring() noexcept;
bool fenced() noexcept;
#endif
Entry staged_entry() noexcept; // owner only, cleared at commit
bool staged_world() noexcept;
inline thread_local unsigned word_depth{};
unsigned dispatch_depth() noexcept;
bool connect(Install worlds, Install with_frames, Remove, Withdraw) noexcept;
bool stage(Entry) noexcept;
bool valid() noexcept;
void commit(bool accepted) noexcept;
bool seal() noexcept;
#ifdef MIS_PAGE_START
bool pair_world_only(Entry verified) noexcept;
#endif
bool revoke(Entry) noexcept; // deferred during dispatch, never unload
bool publishable(uint64_t world) noexcept;
uint64_t current() noexcept;
bool shutdown() noexcept; // outside callbacks, while resources still valid
}
