// SPDX-License-Identifier: MIT
#define MIS_BUILD_PLUGIN
#include <mis/sync.hpp>
#include <mis/expression.hpp>
namespace {
const mis_sync_v1_api* api;
const mis_host* host;
int prepare(mis_call* c){
    mis::Plan plan(c,api);
    std::string_view sample;
    int low{},high{};
    std::string effect;
    if(!plan.get("sample",sample) || !plan.get("low",low) || !plan.get("high",high)
        || low>high || !plan.read("effect",effect))return 0;
    const auto expr=mis::dynamic::parse(sample);
    if(expr.kind!=mis::dynamic::Kind::variable)return 0;
    const std::string key(expr.name);
    return plan.submit("if = { limit = { is_variable_set = "+key+
        " check_variable = { which = "+key+" value >= "+std::to_string(low)+
        " } check_variable = { which = "+key+" value <= "+std::to_string(high)+
        " } } "+effect+" }");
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
    const mis_word spec{"frost_window","planet","sample:string low:int high:int effect:block","Act inside the supplied inclusive temperature interval."};
    s->effect(&spec,prepare,execute);
}
