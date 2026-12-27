// SPDX-License-Identifier: MPL-2.0
#pragma once
#include "callback.h"
#include "../params.h"
#include <memory>
namespace mis::script {
// Serialize only the parsed immutable subtree. Never substitute a run-time value.
inline bool append_block(const Params& items,std::string& dst) {
    for(const auto& p:items) {
        if(p.named) {
            if(p.key.empty() || p.key.find_first_of(" \t\r\n#{}\"=<>!")!=std::string::npos)return false;
            auto& op=p.op;
            if(op!="=" && op!="<" && op!=">" && op!="<=" && op!=">=" && op!="!=" && op!="?=")return false;
            dst+=p.key+" "+op+" ";
        }
        if(p.block) {
            dst+="{ ";
            if(!append_block(p.children,dst))return false;
            dst+="} ";
        } else {
            if(p.value.find_first_of("\"\\\r\n")!=std::string::npos)return false;
            if(p.value.empty() || p.value.find_first_of(" \t#{}=<>!")!=std::string::npos)
                dst+="\""+p.value+"\" ";
            else dst+=p.value+" ";
        }
    }
    return true;
}
inline std::unique_ptr<Callback> from_block(const Params& args,const char* scope,
                                           const char* key,const char* action=nullptr) {
    std::string test,body;
    for(auto& p:args) {
        if(!p.named || !p.block || p.op!="=" || p.children.empty())return {};
        auto dst=p.key=="limit"?&test:p.key==key?&body:nullptr;
        if(!dst || !dst->empty() || !append_block(p.children,*dst))return {};
    }
    if(body.empty())return {};
    return std::make_unique<Callback>(scope,test,body,action);
}
}
