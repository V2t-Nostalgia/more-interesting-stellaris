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
inline bool regular(const fs::path& p){
    return fs::is_regular_file(p);
}
inline std::string utf8(const fs::path& path){
    auto s=path.u8string();
    return {s.begin(),s.end()};
}
inline fs::path module_path(HMODULE module){
    std::wstring path(256,L'\0');
    for(;;){
        auto n=GetModuleFileNameW(module,path.data(),static_cast<DWORD>(path.size()));
        if(!n)throw std::system_error(GetLastError(),std::system_category(),"GetModuleFileNameW");
        if(n<path.size()){path.resize(n);return path;}
        path.resize(path.size()*2);
    }
}
inline std::string sha256(const fs::path& path){
    std::ifstream in(path,std::ios::binary);
    if(!in)throw std::runtime_error("cannot open file for SHA-256");
    struct Hash {
        BCRYPT_HASH_HANDLE h{};
        ~Hash(){if(h)BCryptDestroyHash(h);}
    } hash;
    if(BCryptCreateHash(BCRYPT_SHA256_ALG_HANDLE,&hash.h,nullptr,0,nullptr,0,0))
        throw std::runtime_error("SHA-256 initialization failed");
    unsigned char block[32768],out[32];
    while(in){
        in.read(reinterpret_cast<char*>(block),sizeof block);
        if(in.gcount()&&BCryptHashData(hash.h,block,static_cast<ULONG>(in.gcount()),0))
            throw std::runtime_error("SHA-256 update failed");
    }
    if(!in.eof()||in.bad())throw std::runtime_error("read failed during SHA-256");
    if(BCryptFinishHash(hash.h,out,sizeof out,0))throw std::runtime_error("SHA-256 finalization failed");
    constexpr char digits[]="0123456789abcdef";
    std::string result;
    for(auto b:out){result+=digits[b>>4];result+=digits[b&15];}
    return result;
}
}
