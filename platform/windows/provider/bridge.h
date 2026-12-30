// SPDX-License-Identifier: MPL-2.0
#pragma once
#include "picture462.h"
#include "native462.h"
namespace mis::picture462 {
using namespace ordinary462;
using media::View;
using media::Target;
using media::Restore;
using media::ComPtr;
struct Identity {
    Native n{};
    uint64_t world{},receipt{};
    void* context{};
    int index{};
    bool operator==(const Identity&) const=default;
};
namespace engine {
bool acquire(Identity&,Picture&,bool publishing) noexcept;
bool inspect(Identity&,Picture&,bool publishing) noexcept;
void* create(void*,unsigned,unsigned) noexcept;
void upload(void*,const unsigned char*,unsigned,unsigned,void*) noexcept;
void release(void*) noexcept;
bool swap(const Identity&,Ptr expected,Ptr desired) noexcept;
}
}
