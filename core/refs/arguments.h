// SPDX-License-Identifier: MPL-2.0
#pragma once
#include "dynamic.h"
#include "../params.h"
#include <mis/param.hpp>

namespace mis::dynamic {
// Accept exactly one named scalar. Never fall back to a collapsed last value.
inline const char* scalar(const Params& items, Text key) noexcept {
    const char* result=nullptr;
    for(const auto& item:items) {
        if(item.key!=key) continue;
        if(result || !item.named || item.block || item.op!="=" ||
           item.value.find('\0')!=Text::npos) return nullptr;
        result=item.value.c_str();
    }
    return result;
}
template<class Port, class Subject>
std::optional<double> numeric(Port& port, Subject& subject, const char* raw) {
    if(!raw || !port.active() || !port.live(subject)) return {};
    if(Text(raw).starts_with("var:")) return number(port,subject,raw);
    const auto n=param::parse<double>(raw);
    if(!n) return {};
    return n.value;
}
}
