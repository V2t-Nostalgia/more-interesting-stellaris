// SPDX-License-Identifier: MPL-2.0
#pragma once
#include <windows.h>
#include <bcrypt.h>
#include <shellapi.h>
#include <filesystem>
#include <fstream>
#include <string>
#include <algorithm>
#include <vector>
#include <memory>
#include <nlohmann/json.hpp>
namespace mis::session_input {
namespace fs=std::filesystem;
inline bool regular(const fs::path& p,bool dir=false){
    auto a=GetFileAttributesW(p.c_str());
    return a!=INVALID_FILE_ATTRIBUTES &&
        bool(a&FILE_ATTRIBUTE_DIRECTORY)==dir;
}
inline std::vector<fs::path> film_roots;
inline std::vector<std::string> paths;
inline std::string stream,suffix;
inline bool ranged(std::string_view k){return k.starts_with(stream+"/")&&k.ends_with(suffix);}
struct CloseFilm { void operator()(HANDLE h) const noexcept {CloseHandle(h);} };
using FilmHandle=std::unique_ptr<void,CloseFilm>;
inline std::wstring final_name(HANDLE file){
    auto size=GetFinalPathNameByHandleW(file,nullptr,0,0);
    if(!size)return {};
    std::wstring name(size,L'\0');
    auto n=GetFinalPathNameByHandleW(file,name.data(),size,0);
    if(!n||n>=size)return {};
    name.resize(n);
    return name;
}
// Check the resolved target of the very handle lent to the range reader.
inline FilmHandle source(std::string_view key,const char* origin) try {
    if(!origin||key.find(':')!=key.npos||key.find('\\')!=key.npos)return {};
    if(std::none_of(paths.begin(),paths.end(),[&](auto& dir){return key.starts_with(dir+"/");}))return {};
    for(auto& root:film_roots){
        std::error_code ec;
        if(!fs::equivalent(fs::u8path(origin),root,ec))continue;
        auto path=root;
        for(auto& part:fs::u8path(key)){
            if(part.empty()||part==".."||part=="."||part.has_root_path()||!regular(path,true))return {};
            path/=part;
        }
        auto dir=CreateFileW(root.c_str(),0,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
                             nullptr,OPEN_EXISTING,FILE_FLAG_BACKUP_SEMANTICS,nullptr);
        if(dir==INVALID_HANDLE_VALUE)return {};
        FilmHandle parent(dir);
        auto h=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,0,nullptr);
        if(h==INVALID_HANDLE_VALUE)return {};
        FilmHandle file(h);
        auto prefix=final_name(dir);
        if(prefix.empty())return {};
        if(prefix.back()!=L'\\')prefix+=L'\\';
        if(final_name(h).starts_with(prefix))return file;
    }
    return {};
}catch(...){return {};}
inline bool pinned(const fs::path& p,const char* hex) try {
    if(!hex||strlen(hex)!=64||!regular(p))return false;
    std::ifstream in(p,std::ios::binary);
    if(!in)return false;
    BCRYPT_HASH_HANDLE hash{};
    if(BCryptCreateHash(BCRYPT_SHA256_ALG_HANDLE,&hash,nullptr,0,nullptr,0,0))return false;
    std::unique_ptr<void,decltype(&BCryptDestroyHash)> cleanup(hash,BCryptDestroyHash);
    char buffer[32768];
    uintmax_t bytes=0;
    while(in.read(buffer,sizeof buffer)||in.gcount()){
        auto n=ULONG(in.gcount());
        if(BCryptHashData(hash,reinterpret_cast<PUCHAR>(buffer),n,0))return false;
        bytes+=n;
    }
    unsigned char d[32]{};
    if(in.bad()||!in.eof()||!bytes||bytes!=fs::file_size(p)||BCryptFinishHash(hash,d,sizeof d,0))return false;
    constexpr char h[]="0123456789abcdef";
    for(auto v:d)if(*hex++!=h[v>>4] || *hex++!=h[v&15])return false;
    return !*hex;
}catch(...){return false;}
}
