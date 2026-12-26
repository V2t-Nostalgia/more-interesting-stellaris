// SPDX-License-Identifier: MPL-2.0
#pragma once
#include <mis/mis.h>
#include <span>

namespace mis {
const mis_host* host();
bool has_words();
struct Expected { const char* name; bool trigger; uint64_t scopes; const char* params; bool text=false; bool world_effect=false; bool page=false; };
bool admit(void (*entry)(const mis_host*), std::span<const Expected> expected, void* image=nullptr);
bool finish_plugins();
void register_words();
void diagnostic(const char* message);
}
