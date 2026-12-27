// SPDX-License-Identifier: MIT
#pragma once
#include <mis/mis.h>
#include <charconv>
#include <cmath>
#include <string_view>
#include <type_traits>

namespace mis::param {
enum class Status { missing, valid, invalid };
template<class T> struct Result {
    Status status;
    T value;
    explicit operator bool() const noexcept { return status == Status::valid; }
};

template<class T> Result<T> parse(const char* raw) noexcept {
    if (!raw) return {Status::missing, {}};
    const std::string_view s(raw);
    if constexpr (std::is_same_v<T, std::string_view>) {
        return {Status::valid, s};
    } else if constexpr (std::is_same_v<T, bool>) {
        if (s == "yes" || s == "no") return {Status::valid, s == "yes"};
    } else {
        static_assert(std::is_same_v<T, int> || std::is_same_v<T, double>);
        T v{};
        const auto end = raw + s.size();
        auto r = std::from_chars(raw, end, v);
        if (r.ec == std::errc{} && r.ptr == end && std::isfinite(v))
            return {Status::valid, v};
    }
    return {Status::invalid, {}};
}

template<class T> Result<T> get(const mis_host* api, mis_call* c, const char* key) {
    return parse<T>(api->arg(c, key));
}
}
