// SPDX-License-Identifier: MPL-2.0
#pragma once
#include <mis/param.hpp>
#include <limits>
#include <optional>
#include <sstream>
#include <string>

namespace mis::param {
template<class T> Result<T> number(std::optional<double> n) noexcept {
    static_assert(std::is_same_v<T,int> || std::is_same_v<T,double>);
    if (!n) return {Status::missing, {}};
    if (!std::isfinite(*n)) return {Status::invalid, {}};
    if constexpr (std::is_same_v<T,int>) {
        if (*n < (std::numeric_limits<int>::min)() || *n > (std::numeric_limits<int>::max)()
            || std::trunc(*n) != *n) return {Status::invalid, {}};
    }
    return {Status::valid, static_cast<T>(*n)};
}

inline Status check(std::string_view type, const char* raw) {
    if (type == "int") return parse<int>(raw).status;
    if (type == "float") return parse<double>(raw).status;
    if (type == "bool") return parse<bool>(raw).status;
    // Legacy untyped and extension fields retain presence-only validation.
    return parse<std::string_view>(raw).status;
}

inline std::string message(const std::string& word, const std::string& key,
                           const std::string& type, Status status) {
    return word + (status == Status::missing ? ": missing parameter " : ": invalid parameter ")
         + key + (type.empty() ? "" : " (expected " + (type=="bool" ? "yes/no" : type) + ")");
}

template<class Inspect> bool validate(const std::string& spec, Inspect inspect) {
    std::istringstream fields(spec);
    bool valid = true;
    for (std::string field; fields >> field;) {
        auto i = field.find(':');
        if (!inspect(field.substr(0,i), i == std::string::npos ? std::string{} : field.substr(i+1)))
            valid = false;
    }
    return valid;
}

// M-059 named entries. Repeat at each nesting level with its own declaration.
template<class Entries, class Report>
bool ordered(const std::string& word, const std::string& spec, const Entries& entries,
             const std::string& location, Report report) {
    return validate(spec,[&](const auto& key, const auto& type) {
        bool seen = false, ok = true;
        for (const auto& e : entries) {
            if (!e.named || e.key != key) continue;
            seen = true;
            auto status = type == "block" ? (e.block ? Status::valid : Status::invalid) :
                          e.block ? Status::invalid : check(type,e.value.c_str());
            if (status != Status::valid) {
                report(e.location.empty() ? location : e.location, message(word,key,type,status));
                ok = false;
            }
        }
        if (!seen) report(location,message(word,key,type,Status::missing));
        return seen && ok;
    });
}
}
