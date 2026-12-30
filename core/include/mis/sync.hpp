// SPDX-License-Identifier: MIT
#pragma once
#include <mis/language.hpp>
#include <string>
using mis_plan_fn = int (*)(mis_call*);
using mis_run_fn = void (*)(mis_call*);
struct mis_sync_v1_api {
    size_t size;
    mis_item_at_fn at;
    void (*effect)(const mis_word*,mis_plan_fn,mis_run_fn);
    // During plan only. Borrow result until next block call. submit copies.
    const char* (*block)(mis_call*,const void*);
    int (*submit)(mis_call*,const char*);
    // Native effect callback only. take selects a pending route once.
    int (*play)(mis_call*);
    int (*arm)(mis_call*);
    int (*take)(mis_call*);
    // Use the same synchronized occurrence id at both ends. Zero is the legacy slot.
    int (*arm_instance)(mis_call*,uint64_t);
    int (*take_instance)(mis_call*,uint64_t);
};
using mis_sync_entry = void (*)(const mis_host*,const mis_sync_v1_api*);
namespace mis {
struct Plan : Block {
    const mis_sync_v1_api* api;
    Plan(mis_call* c,const mis_sync_v1_api* a):Block{c,a->at},api(a){}
    bool read(std::string_view key,std::string& out,bool required=true) const {
        mis_item x{};
        bool found=false;
        out.clear();
        for(size_t i=0;at(call,nullptr,i,&x);++i){
            if(!x.key || key!=x.key)continue;
            if(found || x.value || !x.op || std::string_view(x.op)!="=")return false;
            auto s=api->block(call,x.node);
            if(!s || !*s)return false;
            out=s;
            found=true;
        }
        return found || !required;
    }
    int submit(const std::string& body) const {
        return body.find(char(0))==body.npos && api->submit(call,body.c_str());
    }
};
}
