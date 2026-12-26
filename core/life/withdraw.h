// SPDX-License-Identifier: MPL-2.0
#pragma once
#include "bind.h"
namespace mis::life {
// One serialized owner. Arm before ready, retain both providers through leave.
class TextMedia final {
    uint64_t generation{};
    Withdraw text{}, media{};
    bool busy{};
public:
    TextMedia() = default;
    TextMedia(const TextMedia&)=delete;
    TextMedia& operator=(const TextMedia&)=delete;
    bool arm(uint64_t id, Withdraw t, Withdraw m) noexcept {
        if (retiring() || busy || text || media || id<=generation || !t || !m) return false;
        generation=id;
        text=t;
        media=m;
        return true;
    }
    bool drain(uint64_t id) noexcept {
        if (busy || id!=generation || (!text && !media)) return false;
        busy=true;
        if (text && text(id)) text=nullptr;
        if (media && media(id)) media=nullptr;
        busy=false;
        return !text && !media;
    }
};
}
