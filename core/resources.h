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
    return a!=INVALID_FILE_ATTRIBUTES && !(a&FILE_ATTRIBUTE_REPARSE_POINT) &&
        bool(a&FILE_ATTRIBUTE_DIRECTORY)==dir;
}
inline bool digest(std::string_view b,const char* hex){
    unsigned char d[32]{};
    BCRYPT_ALG_HANDLE alg{};
    if(BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,nullptr,0))return false;
    auto err=BCryptHash(alg,nullptr,0,(PUCHAR)b.data(),ULONG(b.size()),d,sizeof d);
    BCryptCloseAlgorithmProvider(alg,0);
    constexpr char h[]="0123456789abcdef";
    if(err)return false;
    for(auto v:d)if(*hex++!=h[v>>4] || *hex++!=h[v&15])return false;
    return !*hex;
}
inline bool pinned(const fs::path& p,const char* hex){
    if(!hex||strlen(hex)!=64||!regular(p))return false;
    if(fs::file_size(p)>16*1024*1024)return false;
    std::ifstream in(p,std::ios::binary);
    std::string b(std::istreambuf_iterator<char>(in),{});
    if(in.bad()||b.empty()||b.size()!=fs::file_size(p))return false;
    return digest(b,hex);
}
}
