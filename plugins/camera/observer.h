// SPDX-License-Identifier: MIT
#pragma once
#include <cstdint>

namespace camera {
// One per local viewer, on its presentation thread. Snapshot owns only
// local data. Its reset must never access the world. Callbacks are
// synchronous, nonthrowing and must not retain the snapshot reference.
template<class Snapshot>
class Observer {
public:
    class Ticket {
        friend class Observer;
        const Observer* source_{};
        std::uint64_t serial_{};
    };
private:
    Snapshot saved_{};
    std::uint64_t serial_{};
    bool held_{}, inside_{};

    void clear() noexcept {
        saved_ = Snapshot{};
        held_ = false;
    }
public:
    Observer() = default;
    Observer(const Observer&) = delete;
    Observer& operator=(const Observer&) = delete;

    bool owns(Ticket t) const noexcept {
        return held_ && !inside_ && t.source_ == this && t.serial_ == serial_;
    }

    // Capture must roll back partial writes if it fails. Busy requests
    // are dropped, never queued. A refused request leaves the ticket alone.
    template<class Capture>
    bool begin(Ticket& t, Capture capture) noexcept {
        if (held_ || inside_ || serial_ == UINT64_MAX) return false;
        inside_ = true;
        held_ = capture(saved_);
        if (held_) {
            t.source_ = this;
            t.serial_ = ++serial_;
        } else clear();
        inside_ = false;
        return held_;
    }

    template<class Step>
    bool use(Ticket t, Step step) noexcept {
        if (!owns(t)) return false;
        inside_ = true;
        const bool ok = step(saved_);
        inside_ = false;
        return ok;
    }

    template<class Restore>
    bool finish(Ticket t, Restore restore) noexcept {
        if (!owns(t)) return false;
        inside_ = true;
        const bool ok = restore(saved_);
        clear();
        inside_ = false;
        return ok;
    }

    bool discard(Ticket t) noexcept {
        if (!owns(t)) return false;
        clear();
        return true;
    }
};
}
