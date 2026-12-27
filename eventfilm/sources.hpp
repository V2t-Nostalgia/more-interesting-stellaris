// SPDX-License-Identifier: MPL-2.0
#pragma once
#include <mis/event_media.h>
#include <filesystem>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace mis::eventfilm {
struct Source {
    std::filesystem::path root;
    std::string digest;
};
using Sources = std::map<std::string, Source, std::less<>>;
namespace detail {
using Texts = std::map<std::string,std::string>;
inline mis_status list(void* context,const char*,mis_resource_path_callback emit,void* dst){
    for(auto& [path,text]:*static_cast<Texts*>(context))emit(path.c_str(),dst);
    return MIS_STATUS_OK;
}
inline mis_status read(void* context,const char* path,const uint8_t** data,size_t* n,void** handle){
    auto& texts=*static_cast<Texts*>(context);
    auto it=texts.find(path);
    if(it==texts.end())return MIS_STATUS_RESOURCE_ERROR;
    *data=reinterpret_cast<const uint8_t*>(it->second.data());
    *n=it->second.size();
    *handle=nullptr;
    return MIS_STATUS_OK;
}
inline void release(void*,void*){}
inline std::string folded(std::string s){
    for(auto& c:s)if(c>='A'&&c<='Z')c+=32;
    return s;
}
}
// packages: pairs of verified root and per-package digest map. read_checked
// must validate the bytes it returns. Publish only after the entire pass.
template<class Packages,class Read>
bool index_sources(const Packages& packages,Read read_checked,Sources& out){
    Sources result;
    std::set<std::string> paths,keys;
    for(const auto& [root,files]:packages){
        detail::Texts declarations;
        for(const auto& [path,hash]:files){
            const bool text=path.starts_with("mis/event_media/");
            if(!text&&!path.starts_with("mis/event_videos/"))continue;
            if(path.find('/',path.find('/',4)+1)!=path.npos ||
               !paths.emplace(detail::folded(path)).second)return false;
            result.emplace(path,Source{root,hash});
            if(text&&!read_checked(root,path,hash,declarations[path]))return false;
        }
        if(declarations.empty())continue;
        mis_resource_provider provider{1,sizeof(provider),&declarations,detail::list,detail::read,detail::release};
        mis_event_media_catalog* raw{};
        mis_event_media_error error{};
        auto status=mis_event_media_scan(&provider,"mis/event_media",&raw,&error);
        std::unique_ptr<mis_event_media_catalog,decltype(&mis_event_media_release)> catalog(raw,mis_event_media_release);
        if(status!=MIS_STATUS_OK||!raw)return false;
        for(size_t i=0;i<mis_event_media_count(raw);++i){
            mis_event_media_entry entry{};
            if(mis_event_media_get(raw,i,&entry)!=MIS_STATUS_OK)return false;
            const std::string_view path=entry.resource_path;
            if(!keys.emplace(detail::folded(entry.picture_key)).second ||
               !path.starts_with("mis/event_videos/")||!path.ends_with(".mjf")||
               !files.contains(std::string(path)))return false;
        }
    }
    out.swap(result);
    return true;
}
}
