// SPDX-License-Identifier: MPL-2.0
#pragma once
#include <mis/sync.hpp>
#include "life/bind.h"
namespace mis::language {
// Synchronous parsing and execution supplied by the engine integration.
mis_sync_v1_api api(mis_item_at_fn items,decltype(mis_sync_v1_api::effect) declare);
bool record(const void* node,mis_call* call,mis_plan_fn plan,uint64_t declared,uint64_t native);
void forget(const void* node);
void invoke(const void* node,const void* scope,life::Entry publisher,mis_call* call,mis_run_fn run);
// Only the owner of the word registry can confirm a live node.
bool registered(const void* node,life::Entry publisher,uint64_t kind) noexcept;
void open() noexcept;
void close() noexcept;
}
