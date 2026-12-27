// SPDX-License-Identifier: MPL-2.0
#pragma once
#include <cmath>
#include <optional>
#include <string_view>

namespace mis::dynamic {
using Text = std::string_view;
enum class Kind { invalid, current, target, variable };
struct Expression { Kind kind{}; Text name{}; };
constexpr Expression parse(Text s) noexcept {
    if (s=="this" || s=="THIS") return {Kind::current,{}};
    Kind kind{};
    if (s.starts_with("var:")) { s.remove_prefix(4); kind=Kind::variable; }
    else if (s.starts_with("event_target:")) { s.remove_prefix(13); kind=Kind::target; }
    else return {};
    if (s.empty()) return {};
    for (char c:s)
        if (!(c=='_' || (c>='a' && c<='z') || (c>='A' && c<='Z') ||
              (c>='0' && c<='9'))) return {};
    return {kind,s};
}

}
