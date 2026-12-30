// SPDX-License-Identifier: MIT
#define MIS_BUILD_PLUGIN
#include <mis/sync.hpp>
#include <mis/expression.hpp>
#include <charconv>
#include <cstddef>
namespace {
const mis_host* api;
mis_item_at_fn items;
int funded(mis_call* c) {
    mis::Block root{c,items};
    int budget{};
    if(!root.get("budget",budget) || budget<0)return 0;
    bool any=false, covered=true;
    if(!root.each("request",[&](mis::Block row) {
        int cost{};
        bool approved{};
        if(!row.get("cost",cost) || cost<0 || !row.get("approved",approved))return false;
        if(approved){
            any=true;
            if(cost>budget)covered=false;
            else budget-=cost;
        }
        return true;
    })) {
        api->log(c,"coop_funded: each request needs nonnegative integer cost and approved = yes/no");
        return 0;
    }
    return any && covered;
}
}
void mis_plugin(const mis_host*) {}
extern "C" __declspec(dllexport) void mis_language_v1(const mis_host* h,const mis_language_v1_api* ext) {
    if (!h || h->abi!=MIS_ABI || !h->trigger || !h->log || !ext || ext->size<sizeof(*ext) || !ext->at)return;
    api=h; items=ext->at;
    static const mis_word spec{"coop_funded","planet","budget:int request:block","Can the approved requests all be funded?"};
    h->trigger(&spec,funded);
 }
namespace {
const mis_sync_v1_api* sync;
int ballot(mis_call* c){
    mis::Plan plan(c,sync);
    std::string done,limit;
    if(!plan.read("on_finished",done)||!plan.read("limit",limit,false))return 0;
    return plan.submit(limit.empty()?done:"if = { limit = { "+limit+" } "+done+" }");
}
int landmarks(mis_call* c){
    mis::Plan plan(c,sync);
    std::string effect,limit;
    if(!plan.read("effect",effect)||!plan.read("limit",limit,false))return 0;
    auto visit=limit.empty()?effect:"if = { limit = { "+limit+" } "+effect+" } ";
    return plan.submit("solar_system = { star = { "+visit+" } every_system_planet = { "
        "limit = { is_star = no is_capital = yes } "+visit+" } }");
}
int award(mis_call* c){
    mis::Plan plan(c,sync);
    std::string body,limit;
    std::string_view target,amount;
    int min{};
    if(!plan.get("target",target)||!plan.get("amount",amount)||!plan.get("minimum",min)
       || !plan.read("effect",body)||!plan.read("limit",limit,false))return 0;
    using namespace mis::dynamic;
    auto object=parse(target),variable=parse(amount);
    if((object.kind!=Kind::target && object.kind!=Kind::current)||variable.kind!=Kind::variable)return 0;
    auto v=std::string(variable.name);
    auto code="if = { limit = { is_variable_set = "+v+" check_variable = { which = "+v+
        " value >= "+std::to_string(min)+" } "+limit+" } "+body+" }";
    if(object.kind==Kind::target){
        auto t=std::string(target);
        code="if = { limit = { exists = "+t+" } "+t+" = { "+code+" } }";
    }
    return plan.submit(code);
}
void begin(mis_call* c){if(!sync->arm(c))api->log(c,"COOP busy");}
void confirm(mis_call* c){if(sync->take(c))sync->play(c);}
void cancel(mis_call* c){if(sync->take(c))api->log(c,"COOP discarded");}

// Zero belongs to the legacy words. Never fall back to that slot on bad input.
uint64_t occurrence(mis_call* c){
    if(sync->size < offsetof(mis_sync_v1_api,take_instance)+sizeof(sync->take_instance)
       || !sync->arm_instance || !sync->take_instance){
        api->log(c,"COOP numbered votes require instance support");
        return 0;
    }
    std::string_view text;
    if(mis::Block{c,items}.get("id",text) && !text.empty()){
        uint64_t id{};
        auto end=text.data()+text.size();
        auto result=std::from_chars(text.data(),end,id);
        if(result.ec==std::errc{} && result.ptr==end && id!=0)return id;
    }
    api->log(c,"COOP expected one positive decimal occurrence id");
    return 0;
}
void begin_instance(mis_call* c){
    auto id=occurrence(c);
    if(id && !sync->arm_instance(c,id))api->log(c,"COOP busy");
}
void confirm_instance(mis_call* c){
    auto id=occurrence(c);
    if(id && sync->take_instance(c,id))sync->play(c);
}
void cancel_instance(mis_call* c){
    auto id=occurrence(c);
    if(id && sync->take_instance(c,id))api->log(c,"COOP discarded");
}
void deliver(mis_call* c){sync->play(c);}
}
extern "C" __declspec(dllexport) void mis_sync_v1(const mis_host* h,const mis_sync_v1_api* s){
    if(!api || h!=api || !s || s->size<offsetof(mis_sync_v1_api,arm_instance))return;
    sync=s;
    const mis_word a{"coop_grant","planet","target:string amount:string minimum:int effect:block","Pay eligible planet"};
    const mis_word b{"mis_each_landmark","planet","effect:block","Visit star and capitals"};
    const mis_word d{"coop_ballot","planet","on_finished:block","Open vote"};
    const mis_word e{"coop_count","planet","","Count once"};
    const mis_word f{"coop_cancel","planet","","Discard vote"};
    const mis_word open{"coop_ballot_instance","planet","id:string on_finished:block","Open a numbered vote"};
    const mis_word count{"coop_count_instance","planet","id:string","Count this vote once"};
    const mis_word discard{"coop_cancel_instance","planet","id:string","Discard this vote"};
    s->effect(&a,award,deliver);
    s->effect(&b,landmarks,deliver);
    s->effect(&d,ballot,begin);
    s->effect(&e,nullptr,confirm);
    s->effect(&f,nullptr,cancel);
    s->effect(&open,ballot,begin_instance);
    s->effect(&count,nullptr,confirm_instance);
    s->effect(&discard,nullptr,cancel_instance);
}
