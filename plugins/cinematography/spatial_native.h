// SPDX-License-Identifier: MIT
#pragma once
#include "spatial.h"
#include <mis/mis.h>

namespace camera::spatial::native {
// Request root is borrowed for this callback only.
const char* request(mis_call*, uint32_t& audience) noexcept;
bool local(uint32_t audience) noexcept;
bool selected(Subject&) noexcept;
bool resolve(void*, Subject, Point&) noexcept;
bool acquire(Pose&) noexcept;
bool apply(const Pose&) noexcept;
void release() noexcept;
void discard() noexcept;
bool from_scope(mis_ref, Subject&) noexcept;
}
