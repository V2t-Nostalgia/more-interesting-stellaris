// SPDX-License-Identifier: MPL-2.0
#pragma once
#include <cstdint>
#include <string_view>
namespace mis::script {
inline constexpr uint64_t sync_domains=2|4|64;
constexpr const char* domain(uint64_t kind) noexcept {
    switch(kind){
        case 2:return "planet";
        case 4:return "country";
        case 64:return "fleet";
        default:return nullptr;
    }
}
constexpr uint64_t domain_id(std::string_view name) noexcept {
    for(uint64_t k:{2,4,64})if(name==domain(k))return k;
    return 0;
}
}
