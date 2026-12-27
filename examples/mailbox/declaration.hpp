// SPDX-License-Identifier: MIT
#pragma once
#include <string>
#include <string_view>

namespace mail {
struct Declaration {
    std::string channel, picture, name, function, fallback, marker;
};

// Keep the two-line format for existing packages. A malformed third line
// never silently selects the legacy publication.
inline bool parse_declaration(std::string_view text, Declaration& out){
    if(text.empty() || text.size()>160)return false;
    auto take=[&](std::string_view key){
        if(!text.starts_with(key))return std::string_view{};
        text.remove_prefix(key.size());
        auto e=text.find('\n');
        auto value=text.substr(0,e);
        text.remove_prefix(e==text.npos?text.size():e+1);
        if(value.ends_with('\r'))value.remove_suffix(1);
        return value;
    };
    auto channel=take("channel=");
    auto picture=take("picture=");
    const bool named=!text.empty();
    auto name=take("name=");
    if(!text.empty() || channel.empty() || channel.size()>48 ||
       channel.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789_-")!=channel.npos ||
       picture.size()<5 || picture.size()>63 || !picture.starts_with("GFX_") ||
       picture.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_")!=picture.npos ||
       (named && (name.empty() || name.front()<'a' || name.front()>'z' ||
         name.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789_")!=name.npos)))return false;
    const std::string prefix(name);
    out={std::string(channel),std::string(picture),prefix,
         named?prefix+"_desc":"m23_desc",
         named?prefix+"_paper":"gi26_silent",
         named?prefix+"_notice":"mis28_local_notice"};
    return true;
}
}

