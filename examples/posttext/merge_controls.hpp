// SPDX-License-Identifier: MIT
#pragma once
#include "controls.hpp"
#include <cstdio>
#include <set>
#include <span>
#include <string>
#include <string_view>
#include <utility>
namespace mis::posttext {
// Supply one snapshot per contributing package, in enabled order.
struct Declaration { std::string owner, bytes; };
inline bool merge_controls(std::span<const Declaration> inputs, std::string& out) {
    using V=std::string_view;
    std::set<V> authors, names;
    std::string joined;
    for (const auto& input:inputs) {
        if(input.owner.empty() || !authors.insert(input.owner).second)return false;
        parse_controls(input.bytes,names,[&](V name,V key){
            joined.append(name).append("=").append(key).push_back('\n');
        },[&](size_t line,const char* reason){
            std::fprintf(stderr,"posttext work %s controls.txt line %zu skipped: %s\n",
                         input.owner.c_str(),line,reason);
        });
    }
    if(joined.empty())return false;
    out.swap(joined);
    return true;
}
}
