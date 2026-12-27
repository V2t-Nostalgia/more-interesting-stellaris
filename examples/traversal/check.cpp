// SPDX-License-Identifier: MIT
#include "survey.h"
#include <cassert>
#include <cstdio>
using namespace mis;
using namespace mis::script;
static Frame frame{};
static int runs;
static std::string compiledPlan;
struct Port {
    bool valid=true;
    bool active(){return valid;}
    bool live(mis_ref r){return r.kind==2 && r.id==7;}
    mis_ref ref(mis_ref r){return r;}
    bool enter(dynamic::Expression e,auto visit){
        if(e.kind!=dynamic::Kind::current)return false;
        visit(frame.subject);return true;
    }
};
Param block(std::string key,Params kids={}){
    Param a{};a.key=key;a.op="=";a.block=a.named=true;a.children=std::move(kids);return a;
}
int main(){
    walk::Registry r;
    assert(survey::camera(r) && !survey::camera(r));
    assert(survey::landmarks(r));
    auto encode=[](const Params& p,std::string& out){for(auto& a:p)out+=a.key+" = yes ";return true;};
    auto cond=block("limit",{block("always")});
    auto body=block("effect",{block("mark"),block("mark")});
    assert(!r.prepare("mis_each_view",{body},encode));
    assert(!r.prepare("every_owned_planet",{body},encode));
    assert(!r.prepare("mis_each_landmark",{cond,cond,body},encode));
    assert(!r.prepare("mis_each_landmark",{cond},encode));
    auto cb=r.prepare("mis_each_landmark",{cond,body},encode);
    assert(cb);
    std::vector<Declaration> ds;
    std::vector<Action> as;
    assert(cb->declare(ds,as));
    frame={Origin::loading,cb.get()};
    Services svc{[]() noexcept{return frame;},
        [](mis_ref r,uint64_t w) noexcept{return r.id==7 && w==1;},
        [](const mis_script& s) noexcept->void*{compiledPlan=s.text;return &compiledPlan;},
        [](void*) noexcept{},nullptr,[](mis_ref,void*) noexcept{++runs;},nullptr,nullptr,nullptr};
    assert(prepare(svc,ds,as));
    assert(compiledPlan.find("star = {")!=compiledPlan.npos && compiledPlan.find("every_system_planet")!=compiledPlan.npos);
    assert(compiledPlan.find("mark = yes mark = yes")!=compiledPlan.npos);
    mis_host h{};h.abi=MIS_ABI;bind(h);
    assert(cb->claim(h) && seal() && begin_world(1));
    frame={Origin::sync_effect,cb.get(),1,{2,7}};
    Port port;
    assert(walk::invoke(port,*cb,h) && runs==1);
    {LocalOnly fence;walk::invoke(port,*cb,h);}
    frame.origin=Origin::presentation;walk::invoke(port,*cb,h);
    frame.origin=Origin::sync_effect;frame.subject.id=8;assert(!walk::invoke(port,*cb,h));
    frame.subject.id=7;
    assert(end_world() && begin_world(2));
    walk::invoke(port,*cb,h);
    assert(runs==1 && end_world() && reset());
    puts("OK registration, domain, native compiledPlan, duplicate effects, subject, local fence and stale world");
}
