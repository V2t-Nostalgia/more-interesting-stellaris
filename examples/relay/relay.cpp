// SPDX-License-Identifier: MIT
#define MIS_BUILD_PLUGIN
#include <mis/sync.hpp>
namespace {
const mis_host* host;
const mis_sync_v1_api* sync;
int prepare(mis_call* call){
    mis::Plan plan(call,sync);
    std::string effect;
    return plan.read("effect",effect) && plan.submit(effect);
}
void run(mis_call* call){
    const auto subject=host->scope(call);
    if(subject.kind && subject.id!=UINT32_MAX)sync->play(call);
}
}
void mis_plugin(const mis_host*){}
extern "C" __declspec(dllexport)
void mis_sync_v1(const mis_host* h,const mis_sync_v1_api* api){
    if(!h || h->abi!=MIS_ABI || !h->scope || !api || api->size<sizeof(*api))return;
    host=h;sync=api;
    const mis_word word{"relay_stamp","country fleet planet","effect:block","Stamp this station in the relay."};
    api->effect(&word,prepare,run);
}
