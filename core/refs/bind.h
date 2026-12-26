// SPDX-License-Identifier: MPL-2.0
#pragma once
#include <mis/mis.h>
#include <optional>
#include <span>
#include <string_view>

namespace mis::refs {
void bind(mis_host&);

// Core only. Both callbacks borrow the current call synchronously.
// live must verify the SAME incarnation and current permission, without reentry.
struct Service {
    bool (*live)(mis_call&, mis_ref) noexcept;
    std::optional<double> (*number)(mis_call&, mis_ref, std::string_view) noexcept;
};
bool prepare(Service) noexcept; // once on the dispatch thread, before host()
void revoke() noexcept;        // before any change of world
bool begin_world(uint64_t serial) noexcept;   // after validation, never during a callback
void stop() noexcept;          // terminal

// Stack only. Default construction masks the caller during non-simulation work.
class Callback final {
public:
    Callback() noexcept;
    Callback(mis_call&, mis_ref src, uint64_t declared_mask,
             std::span<const std::string_view> declared_keys) noexcept;
    Callback(const Callback&) = delete;
    Callback& operator=(const Callback&) = delete;
    ~Callback();
private:
    Callback* previous_;
    mis_call* call_{};
    mis_ref src_{};
    std::span<const std::string_view> keys_{};
    friend bool usable(mis_ref, uint32_t) noexcept;
    friend std::optional<double> lookup(mis_ref, const char*) noexcept;
};
bool script_alive(mis_ref src, uint64_t serial) noexcept;
// expected is the single kind required by the compiled script, never a mask.
bool usable(mis_ref src, uint32_t expected) noexcept;
std::optional<double> lookup(mis_ref src, const char* name) noexcept;
}
