// SPDX-License-Identifier: MIT
#pragma once
#include <charconv>
#include <string_view>
#include <cstdint>

namespace mis::dialogue {
struct Route {
    std::string_view sprite,event,key;
    uint32_t position{};
};
// A compiled route uses zero on entry, otherwise the original option ordinal plus one.
inline bool decode(std::string_view row, Route& r) noexcept {
    const auto a=row.find('|');
    if(a==row.npos || !row.starts_with("GFX_"))return false;
    auto b=row.find('|',a+1);
    if(b==row.npos || b==a+1)return false;
    auto c=row.find('|',b+1);
    if(c==row.npos || !row.ends_with(".video") || row.find('|',c+1)!=row.npos)return false;
    auto start=row.data();
    uint32_t n=0;
    auto result=std::from_chars(start+b+1,start+c,n);
    if(result.ec!=std::errc{} || result.ptr!=start+c)return false;
    r={row.substr(0,a),row.substr(a+1,b-a-1),row.substr(c+1),n};
    return true;
}
}
