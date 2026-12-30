// SPDX-License-Identifier: MPL-2.0
#pragma once
#include "media/film.h"
#include "profile.h"
#include <cstring>
#include <cstddef>
#include <cstdint>
#include <string_view>
namespace mis::ordinary462 {
using Ptr=const void*;

using Repaint=bool (*)(Ptr,Ptr) noexcept;
struct Native {
    Ptr game{},idler{},window{},event{},handle{},definition{},container{},body{},icon{},
        sprite{},type{},graphics{},country{};
    uint32_t windowNumber{},eventNumber{},definitionNumber{};
    bool operator==(const Native&)const=default;
};
struct Picture {Ptr texture,effective; media::View* srv; unsigned width,height;};
namespace detail {
static_assert(sizeof(void*)==8);
inline Ptr add(Ptr p,size_t n) noexcept {return static_cast<const std::byte*>(p)+n;}
template<class T=Ptr>inline T at(Ptr p,size_t n=0) noexcept {
    T v{};std::memcpy(&v,add(p,n),sizeof v);return v;
}
struct Key {
    uint64_t flags[2]{};
    char bytes[16]{};
    uint64_t size{},capacity{15};
    template<size_t N> explicit Key(const char(&s)[N]) noexcept:size(N-1){
        static_assert(N<=16);std::memcpy(bytes,s,N);
    }
};
static_assert(sizeof(Key)==0x30);
inline bool equals(Ptr str,std::string_view s) noexcept {
    const auto n=at<uint64_t>(str,0x10), cap=at<uint64_t>(str,0x18);
    if(n!=s.size()||cap<n)return false;
    auto p=cap<16?str:at(str);
    return p && !std::memcmp(p,s.data(),s.size());
}
inline bool local_scope(Ptr scope,Ptr player) noexcept {
    if(at<uint64_t>(scope,8)!=4)return false;
    auto obj=at(scope,0x1c);
    return at<uint32_t>(scope,0x10)==at<uint32_t>(player,0x20) && (!obj||obj==player);
}
}
}
