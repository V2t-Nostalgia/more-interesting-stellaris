// SPDX-License-Identifier: MPL-2.0
#pragma once
#include <mis/mis.h>
#include "permit.h"
#include <span>
#include <string>
#include <string_view>

namespace mis::text {
void bind(mis_host&);
using Lookup=const char* (*)(std::string_view,mis_ref); // value remains valid until next access
void registry(decltype(mis_host::text),Lookup) noexcept;

// Private, verified host dependencies only. No DLL or SDK entry point.
struct Name { const char* data; uint32_t length; };
using Flag=unsigned char;
using Select=void* (*)(void*,const Name*,void*,Flag*,Flag*) noexcept;
text_source::Publisher publisher(std::string_view,uint64_t registration) noexcept;
uint64_t approve(void*,text_source::Publisher,std::string_view,uint64_t,const char* (*)(mis_call*)) noexcept;
struct Direct {
    Select original{};
    bool (*snapshot)(const void*,uint64_t,mis_ref&) noexcept{};
    bool (*assign)(void*,const char*,size_t) noexcept{}; // atomic, caller owns the temporary
    bool (*open)(Select) noexcept{}; // even false requires close
    bool (*close)() noexcept{}; // revoke, restore, confirm external drain; retryable
    // Frozen approved route vs. the result of THIS original selection.
    // Never infer effective identity from the name or fallback key alone.
    bool (*authorize)(text_source::PublicRoute&) noexcept{};
    bool (*inspect)(const void*,std::string_view&,const void*&) noexcept{};
    // Host only, synchronous, non-reentrant. Compare an independently approved
    // live module/entry and exact word/scope. Receipt is provisional until seal.
    bool (*accept)(void*,text_source::Publisher,std::string_view,uint64_t,uint64_t) noexcept{};
};
struct Keys {
    // Only authenticated Mod declarations in the active language; verify ownership
    // and expected value again inside replace. Failure must leave storage intact.
    bool (*declared)(std::string_view,std::string&) {};
    bool (*replace)(std::string_view,std::string_view,std::string_view) noexcept{};
};
bool prepare(Direct,Keys,std::span<const std::string_view>) noexcept;
bool begin(uint64_t generation) noexcept; // after registration, owner thread
bool end() noexcept; // revoke world, restore keys; false requires retry before reuse
void stop() noexcept; // nonblocking, even from a getter or another thread
bool finish() noexcept; // owner only, retry at quiescence; keep module resident
}
