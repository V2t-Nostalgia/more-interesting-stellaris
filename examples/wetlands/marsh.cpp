// SPDX-License-Identifier: MIT
#define MIS_BUILD_PLUGIN
#include <mis/sync.hpp>
namespace {
const mis_sync_v1_api* api;
int succession(mis_call* call){
    mis::Plan root(call,api);
    std::string script;
    // The earliest matching ecological stage owns this season.
    std::string when;
    mis_item x{};
    for(size_t i=0;api->at(call,nullptr,i,&x);++i){
        if(!x.key || x.value || !x.op || std::string_view(x.op)!="=")return 0;
        auto key=std::string_view(x.key);
        auto body=api->block(call,x.node);
        if(!body || !*body)return 0;
        if(when.empty()){
            if(key!="when")return 0;
            when=body;
        }else{
            if(key!="change")return 0;
            script+=script.empty()?"if":"else_if";
            script+=" = { limit = { "+when+" } "+body+" } ";
            when.clear();
        }
    }
    if(!when.empty() || script.empty())return 0;
    return root.submit(script);
}
void season(mis_call* c){api->play(c);}
}
void mis_plugin(const mis_host*){}
extern "C" __declspec(dllexport)
void mis_sync_v1(const mis_host* host,const mis_sync_v1_api* s){
    if(!host || host->abi!=MIS_ABI || !s || s->size<sizeof(*s))return;
    api=s;
    const mis_word w{"marsh_season","planet","when:block change:block","Advance the first matching habitat stage."};
    api->effect(&w,succession,season);
}
