// SPDX-License-Identifier: MPL-2.0
#pragma once
#include "../params.h"
#include "../refs/dynamic.h"
#include "callback.h"
#include <map>
#include <memory>
#include <string_view>

namespace mis::walk {
using Text=std::string_view;
// Trusted plugin declares a native scope path for each disjoint stream.
// The host never takes a selector, object ID or executable string from a local frame.
struct Branch { std::vector<std::string> path; std::string membership; };
enum class Domain { sync, presentation };
struct Source { Domain domain; std::vector<Branch> branches; };
class Registry {
    std::map<std::string,Source,std::less<>> sources;
public:
    bool add(std::string name,Source source) {
        if(name.empty() || source.branches.empty())return false;
        for(auto& b:source.branches){
            if(b.path.empty())return false;
            for(auto& step:b.path)
                if(step.empty() || step.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_.:")!=std::string::npos)return false;
        }
        return sources.emplace(std::move(name),std::move(source)).second;
    }
    // encode is the host's static block serializer. It must reject malformed tokens.
    template<class Encode>
    std::unique_ptr<script::Callback> prepare(Text word,const Params& args,Encode encode,bool (*local)(const Param&)=nullptr) const {
        auto it=sources.find(word);
        if(it==sources.end())return {};
        const Param *limit=nullptr,*effect=nullptr;
        for(auto& a:args){
            if(!a.named || !a.block || a.op!="=")return {};
            if(a.key=="limit" && !limit)limit=&a;
            else if(a.key=="effect" && !effect)effect=&a;
            else return {};
        }
        if(!effect || effect->children.empty())return {};
        if(it->second.domain==Domain::presentation)
            for(auto& a:effect->children)
                if(!a.named || !a.block || a.op!="=" || !local || !local(a))return {};
        std::string body,condition,plan;
        if(!encode(effect->children,body) || body.empty() ||
           (limit && !encode(limit->children,condition)))return {};
        for(auto& b:it->second.branches){
            for(auto& step:b.path)plan+=step+" = { ";
            plan+="if = { limit = { "+b.membership+" "+condition+" } "+body+" } ";
            for(size_t i=0;i<b.path.size();++i)plan+="} ";
        }
        return std::make_unique<script::Callback>("planet","",std::move(plan));
    }
};
// Scope transitions, limit and PREV are evaluated by the game, never by a local iterator.
template<class Port>
bool invoke(Port& port,const script::Callback& cb,const mis_host& host) {
    return dynamic::visit(port,"this",[&](auto& subject){return cb.invoke(host,port.ref(subject));});
}
}
