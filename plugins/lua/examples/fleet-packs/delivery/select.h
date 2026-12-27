// SPDX-License-Identifier: MIT
#pragma once
#include "files/inventory.h"
#include <set>
#include <vector>
#include <string_view>

namespace mis::fleet_delivery {
inline constexpr char entry[] = "mis/main.lua";
struct Input {
    std::filesystem::path root;
    std::string bytes, digest;
    explicit operator bool() const { return !bytes.empty(); }
};
inline std::string fold(std::string name) {
    for(auto& c:name) if(c>='A' && c<='Z') c+='a'-'A';
    return name;
}

// Each approved root owns its own entry. Never merge by virtual filename.
template<class Regular, class Pinned, class Read, class Hash>
std::vector<Input> select_all(const nlohmann::json& profile, const std::filesystem::path& user,
             std::string_view publisher, Regular regular, Pinned pinned,
             Read read, Hash hash) noexcept {
    using Json=nlohmann::json;
    try {
        std::map<std::string,const Json*> known;
        std::set<std::string> names;
        auto add=[&](const Json& row) {
            auto folder=row.at("folder").get<std::string>();
            return files::folder_name(folder) && names.insert(fold(folder)).second &&
                   known.emplace("mod/"+folder+".mod",&row).second;
        };
        std::set<const Json*> owners;
        auto approve=[&](const Json& pack) {
            const auto& rule=pack.at("script_delivery");
            const auto& row=pack.at("mod_resources");
            return rule.at("folder")==row.at("folder") &&
                   rule.at("publisher").get<std::string>()==publisher &&
                   rule.value("entry",std::string(entry))==entry &&
                   add(row) && owners.insert(&row).second;
        };
        if(profile.contains("script_packages")) {
            const auto& packages=profile.at("script_packages");
            if(!packages.is_array() || packages.empty() || profile.contains("script_delivery")
               || profile.contains("mod_resources")) return {};
            for(const auto& pack:packages) if(!approve(pack)) return {};
        } else if(!approve(profile)) return {};
        if(profile.contains("content_resources")) {
            const auto& rows=profile.at("content_resources");
            if(!rows.is_array()) return {};
            for(auto& row:rows) if(!add(row)) return {};
        }
        if(!regular(user/"dlc_load.json",false)) return {};
        auto enabled=Json::parse(read(user/"dlc_load.json")).at("enabled_mods");
        if(!enabled.is_array()) return {};
        std::vector<Input> result;
        for(auto& item:enabled) {
            auto key=item.get<std::string>();
            auto it=known.find(key);
            if(it==known.end()) return {};
            const auto* row=it->second;
            known.erase(it);
            std::filesystem::path dir;
            files::Digests files;
            if(!files::verify_mod(Json{{"mod_resources",*row}},user/"mod",
                                  regular,pinned,dir,files) || !regular(user/key,false)) return {};
            auto desc=read(dir/"descriptor.mod");
            if(desc.empty() || desc.back()!='\n' || hash(desc)!=files.at("descriptor.mod") ||
               read(user/key)!=desc+"path=\""+dir.generic_string()+"\"\n") return {};
            for(auto& [path,_]:files)
                if(fold(path)==entry && (!owners.contains(row) || path!=entry)) return {};
            if(owners.contains(row)) {
                if(!files.contains(entry) || !regular(dir/"mis",true) ||
                   !regular(dir/entry,false)) return {};
                auto data=read(dir/entry);
                if(data.empty() || data.size()>65536 || hash(data)!=files.at(entry)) return {};
                result.push_back({dir,std::move(data),files.at(entry)});
            }
        }
        return result;
    } catch(...) { return {}; }
}

template<class Regular, class Pinned, class Read, class Hash>
Input select(const nlohmann::json& profile, const std::filesystem::path& user,
             std::string_view publisher, Regular regular, Pinned pinned,
             Read read, Hash hash) noexcept {
    if(profile.contains("script_packages")) return {};
    auto inputs=select_all(profile,user,publisher,regular,pinned,read,hash);
    return inputs.size()==1 ? std::move(inputs.front()) : Input{};
}
}
