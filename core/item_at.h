// SPDX-License-Identifier: MIT
#pragma once
#include "call.h"
namespace mis {
inline int item_at(mis_call* c, const void* parent, size_t i, mis_item* out) {
    if (!c || !out) return 0;
    const auto& group = parent ? static_cast<const Param*>(parent)->children : c->args.items;
    if (i >= group.size()) return 0;
    const auto& p = group[i];
    *out = {&p, p.named ? p.key.c_str() : nullptr, p.block ? nullptr : p.value.c_str(),
            p.location.c_str(), p.named ? p.op.c_str() : nullptr, p.token};
    return 1;
}
}
