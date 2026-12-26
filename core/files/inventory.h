// SPDX-License-Identifier: MIT
#pragma once
#include <algorithm>
#include <filesystem>
#include <map>
#include <string>
#include <nlohmann/json.hpp>

namespace mis::files {
// One trusted delivery profile, one enabled unpacked Mod. Never follow a link
// or build a pathname from a manifest file key. Call before publishing a view.
using Digests = std::map<std::string,std::string,std::less<>>;
inline bool folder_name(const std::string& name) {
    if(name.empty() || name.size()>128) return false;
    for(unsigned char c:name)
        if(!(c>='a'&&c<='z') && !(c>='A'&&c<='Z') &&
           !(c>='0'&&c<='9') && c!='_' && c!='-') return false;
    auto upper=name;
    for(auto& c:upper) if(c>='a'&&c<='z') c-=32;
    return upper!="CON" && upper!="PRN" && upper!="AUX" && upper!="NUL" &&
        !(upper.size()==4 && (upper.starts_with("COM")||upper.starts_with("LPT")) &&
          upper[3]>='0' && upper[3]<='9');
}
template<class Regular,class Pinned>
bool verify_mod(const nlohmann::json& profile,const std::filesystem::path& mods,
                Regular regular,Pinned pinned,std::filesystem::path& root,Digests& approved) noexcept {
    namespace fs=std::filesystem;
    root.clear();
    approved.clear();
    try {
        const auto& spec=profile.at("mod_resources");
        auto name=spec.at("folder").get<std::string>();
        if(spec.at("format")!=1 || !folder_name(name) || !regular(mods,true)) return false;
        auto dir=mods/name;
        if(!regular(dir,true) || !spec.at("files").is_object()) return false;
        auto entries=spec.at("files").get<Digests>();
        if(entries.empty() || entries.size()>4096 || !entries.contains("descriptor.mod")) return false;
        size_t seen=0;
        for(const auto& item:fs::recursive_directory_iterator(dir)){
            const auto& p=item.path();
            if(regular(p,true)) continue;
            if(!regular(p,false) || !item.is_regular_file()) return false;
            auto u=p.lexically_relative(dir).generic_u8string();
            auto it=entries.find(std::string(reinterpret_cast<const char*>(u.data()),u.size()));
            if(it==entries.end() || it->second.size()!=64 || !pinned(p,it->second.c_str())) return false;
            ++seen;
        }
        if(seen!=entries.size()) return false;
        root=std::move(dir);
        approved.swap(entries);
        return true;
    }catch(...){ return false; }
}
}
