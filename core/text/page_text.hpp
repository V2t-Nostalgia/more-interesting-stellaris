// SPDX-License-Identifier: MIT
#pragma once
#include <vector>
#include <cstdint>
#include <string>
#include <map>
#include <memory>

namespace mis::text {
// Owner thread only. Reuse the provider's increasing occurrence number.
// No control, plugin string pointer or callback survives update().
class PageText {
    struct State {
        std::vector<std::string> last;
        bool active=true, updating=false;
    };
    std::map<std::uint64_t,std::shared_ptr<State>> live_;
    std::uint64_t latest_{};
public:
    PageText() = default;
    PageText(const PageText&) = delete;
    PageText& operator=(const PageText&) = delete;

    bool begin(std::uint64_t serial) noexcept try {
        if (serial <= latest_) return false;
        live_.emplace(serial,std::make_shared<State>());
        latest_ = serial;
        return true;
    } catch (...) { return false; }
    bool retire(std::uint64_t serial) noexcept {
        auto it=live_.find(serial);
        if (it==live_.end()) return false;
        it->second->active=false;
        live_.erase(it);
        return true;
    }

    // slots is the provider's verified, non-owning array, indexed by control_name.
    // Query returns control_value(i). Write must check permission and readback.
    template<class Slots, class Query, class Write>
    bool update(std::uint64_t serial, const Slots& slots, Query query, Write write) {
        auto it=live_.find(serial);
        if (it==live_.end()) return false;
        // Retiring a receiver inside query/write revokes it immediately.
        // Keep its strings alive only until this stack frame unwinds.
        auto page=it->second;
        if (page->updating) return false;
        page->last.resize(slots.size());
        struct Reset { bool& flag; ~Reset() { flag = false; } } reset{page->updating};
        page->updating=true;
        for (unsigned i = 0; i < slots.size(); ++i) {
            if (!slots[i]) continue;
            const char* text = query(i);
            if (!page->active) return false;
            if (!text || !*text || page->last[i] == text) continue;
            std::string copy(text);
            if (!write(i, copy.c_str()) || !page->active) return false;
            page->last[i].swap(copy);
        }
        return true;
    }
};
}

