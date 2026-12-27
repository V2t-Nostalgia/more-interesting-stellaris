// SPDX-License-Identifier: MIT
#pragma once
#include <mis/items.h>
#include <mis/param.hpp>
struct mis_language_v1_api { size_t size; mis_item_at_fn at; };
using mis_language_entry = void (*)(const mis_host*,const mis_language_v1_api*);
namespace mis {
struct Block {
    mis_call* call;
    mis_item_at_fn at;
    const void* node=nullptr;
    template<class Fn> bool each(std::string_view name,Fn accept) const {
        mis_item x{};
        bool found=false;
        for(size_t i=0;at(call,node,i,&x);++i) {
            if(!x.key || name!=x.key)continue;
            if(x.value || !accept(Block{call,at,x.node}))return false;
            found=true;
        }
        return found;
    }
    template<class T> bool get(std::string_view name,T& out) const {
        mis_item x{};
        bool found=false;
        for(size_t i=0;at(call,node,i,&x);++i) {
            if(!x.key || name!=x.key)continue;
            auto v=param::parse<T>(x.value);
            if(found || !v)return false;
            found=true;
            out=v.value;
        }
        return found;
    }
};
}
