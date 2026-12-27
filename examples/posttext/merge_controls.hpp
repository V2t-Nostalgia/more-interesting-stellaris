// SPDX-License-Identifier: MIT
#pragma once
#include <map>
#include <set>
#include <span>
#include <string>
#include <string_view>
#include <utility>
namespace mis::posttext {
// Supply one digest-checked snapshot per contributing package, in enabled order.
struct Declaration { std::string owner, bytes; };
inline bool merge_controls(std::span<const Declaration> inputs, std::string& out) {
    using V=std::string_view;
    std::set<V> authors, names;
    std::map<V,V> routes;
    std::string joined;
    for (const auto& input:inputs) {
        if(input.owner.empty() || !authors.insert(input.owner).second ||
           input.bytes.empty() || input.bytes.size()>4096) return false;
        V rest=input.bytes;
        while(!rest.empty()) {
            auto end=rest.find('\n');
            auto line=rest.substr(0,end);
            rest.remove_prefix(end==V::npos ? rest.size() : end+1);
            if(line.ends_with('\r'))line.remove_suffix(1);
            auto sep=line.find('=');
            if(!sep || sep>15 || names.size()>=32)return false;
            auto name=line.substr(0,sep), channel=line.substr(sep+1);
            if(name.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_")!=V::npos ||
               channel.empty() || channel.size()>48 ||
               channel.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789_.-")!=V::npos ||
               !names.insert(name).second)return false;
            auto [it,added]=routes.emplace(channel,input.owner);
            if(!added && it->second!=input.owner)return false;
            joined.append(line).push_back('\n');
        }
    }
    if(joined.empty() || joined.size()>4096)return false;
    out.swap(joined);
    return true;
}
}
