// SPDX-License-Identifier: MPL-2.0
#pragma once
#include <cstdint>
namespace session {
bool install(uintptr_t);
bool matches(uint64_t epoch,const void* world) noexcept;
bool active() noexcept;
bool local_audience(const void*) noexcept;
}
