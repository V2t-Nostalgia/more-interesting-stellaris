// SPDX-License-Identifier: MIT
#pragma once
// Only after a pending startup abort, at a quiescent owner-thread boundary.
namespace mis { bool retry_startup_stop() noexcept; }
#include <mis/mis.h>

namespace mis::services {
bool closed() noexcept;
void close_admission() noexcept;
using Binder = void (*)(mis_host&);
struct Groups {
    Binder life{}, files{}, refs{}, script{}, text{}, media{};
};
// Private table assembly. No fields or exports are added to the C SDK.
void compose(mis_host&, const Groups&);
void connect(mis_host&);
}
