// SPDX-License-Identifier: MIT
#pragma once
#include <array>
#include <cstdint>
#include <string>

namespace mis::posttext {
// Owner thread only. Reuse the provider's increasing occurrence number.
// No control, plugin string pointer or callback survives update().
class PageText {
    std::array<std::string,32> last_{};
    std::uint64_t latest_{};
    bool active_{}, updating_{};

    bool current(std::uint64_t serial) const noexcept {
        return active_ && serial == latest_;
    }
public:
    PageText() = default;
    PageText(const PageText&) = delete;
    PageText& operator=(const PageText&) = delete;

    bool begin(std::uint64_t serial) noexcept {
        if (active_ || updating_ || serial <= latest_) return false;
        latest_ = serial;
        active_ = true;
        return true;
    }
    bool retire(std::uint64_t serial) noexcept {
        if (!current(serial)) return false;
        active_ = false;
        for (auto& text : last_) text.clear();
        return true;
    }

    // slots is the provider's verified, non-owning array, indexed by control_name.
    // Query returns control_value(i). Write must check permission and readback.
    template<class Slots, class Query, class Write>
    bool update(std::uint64_t serial, const Slots& slots, Query query, Write write) {
        if (!current(serial) || updating_ || slots.size() > last_.size()) return false;
        struct Reset { bool& flag; ~Reset() { flag = false; } } reset{updating_};
        updating_ = true;
        for (unsigned i = 0; i < slots.size(); ++i) {
            if (!slots[i]) continue;
            const char* text = query(i);
            if (!current(serial)) return false;
            if (!text || !*text || last_[i] == text) continue;
            std::string copy(text);
            if (!write(i, copy.c_str()) || !current(serial)) return false;
            last_[i].swap(copy);
        }
        return true;
    }
};
}

