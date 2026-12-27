// SPDX-License-Identifier: MIT
#define MIS_BUILD_PLUGIN
#include <mis/sync.hpp>
#include <mis/expression.hpp>
namespace {
const mis_sync_v1_api* api;
const mis_host* host;
int prepare(mis_call* c){
    mis::Plan plan(c,api);
    int edition{};
    if(!plan.get("edition",edition) || edition<1)return 0;
    std::string selected;
    size_t index=0;
    if(!plan.each("page",[&](mis::Block page){
        auto text=api->block(c,page.node);
        if(!text || !*text)return false;
        if(++index==static_cast<size_t>(edition))selected=text;
        return true;
    }))return 0;
    return !selected.empty() && plan.submit(selected);
}
void execute(mis_call* c){
    auto subject=host->scope(c);
    if(subject.kind && subject.id!=UINT32_MAX)api->play(c);
}
}
void mis_plugin(const mis_host*){}
extern "C" __declspec(dllexport)
void mis_sync_v1(const mis_host* h,const mis_sync_v1_api* s){
    if(!h || h->abi!=MIS_ABI || !h->scope || !s || s->size<sizeof(*s))return;
    host=h;api=s;
    const mis_word spec{"folio_publish","planet country fleet","edition:int page:block","Publish one numbered page in written order."};
    s->effect(&spec,prepare,execute);
}
