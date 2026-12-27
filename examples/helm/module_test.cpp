// SPDX-License-Identifier: MIT
#include "module.h"
#include <cassert>
#include <set>
using namespace helm::module;
namespace {
void (*enter)(),(*leave)(),(*step)(void*);
void (*grant)(mis_call*);
int (*bound)(mis_call*);
mis_ref ticket{};
int frames{}, grants{}, ends{};
std::set<std::string> names;
struct Probe {
    static void poll(Driver&,decltype(&Driver::decide)) { ++frames; }
    static void detach() { ++ends; }
    static int test(mis_ref r,unsigned i) { return r.id==4 && i==73; }
    static void effect(mis_ref,Effect i) { assert(i==take); ++grants; }
};
}
int main() {
    mis_host h{};
    h.abi=MIS_ABI;
    h.scope=[](mis_call*){return ticket;};
    h.effect=[](const mis_word* w,void(*fn)(mis_call*)){
        assert(names.emplace(w->name).second);
        if(std::string(w->name)=="helm43_take")grant=fn;
    };
    h.trigger=[](const mis_word* w,int(*fn)(mis_call*)){
        assert(names.emplace(w->name).second);
        if(std::string(w->name)=="helm43_bound")bound=fn;
    };
    h.on_world=[](void(*a)(),void(*b)()){enter=a;leave=b;};
    using M=Module<Probe>;
    M::start(&h);
    assert(names.empty());
    h.each_frame=[](void(*f)(void*),void*){step=f;};
    M::start(&h);
    assert(names.size()==85 && grant && bound);
    step(nullptr);
    assert(!frames);
    enter(); step(nullptr);
    ticket={64,4};grant(nullptr);
    assert(!grants && bound(nullptr));
    ticket={8,4};grant(nullptr);
    assert(grants==1 && !bound(nullptr) && frames==1);
    auto& d=M::driver;
    helm::Seat seat{1,2,7,3};
    d.control.request.begin(0);
    assert(!d.control.grant(1,seat,seat,false));
    d.control.request.begin(1);
    assert(d.control.grant(2,seat,seat,true));
    assert(d.control.action(1,true,false));
    assert(d.decide(true,false,false,false,65535,100,helm::Button::none)==helm::Button::launch);
    using helm::Button;
    assert(d.control.action(helm::left,true,false));
    d.interrupt(false,true);
    assert(!d.control.course.keys.down && !d.control.course.count);
    assert(d.decide(false,true,true,false,0,110,Button::port)==Button::none);
    assert(!d.control.action(helm::brake,true,false));
    assert(!d.resume(seat,{1,2,8,3},true,false));
    assert(!d.resume(seat,seat,false,false));
    assert(d.resume(seat,seat,false,true));
    assert(!d.control.action(helm::brake,true,true));
    assert(!d.control.action(helm::brake,false,false));
    assert(!d.control.action(helm::forward,false,false));
    assert(d.decide(false,true,true,false,0,120,Button::none)==Button::none);
    assert(d.control.action(helm::left,true,false));
    assert(d.control.action(helm::left,false,false));
    assert(d.deferTurn(true,6,6) && !d.deferTurn(false,6,6) && !d.deferTurn(true,8,8));
    assert(d.decide(false,true,true,true,0,120,Button::none)==Button::none);
    assert(d.control.course.count==1);
    assert(d.decide(false,true,true,false,0,121,Button::none)==Button::port);
    assert(d.control.action(helm::right,true,false));
    assert(d.control.action(helm::right,false,false));
    assert(d.decide(false,true,true,false,0,122,Button::none)==Button::none);
    assert(d.decide(false,true,true,false,1,124,Button::none)==Button::starboard);
    leave();step(nullptr);grant(nullptr);
    assert(ends==1 && frames==1 && grants==1 && !d.control.driving());
}
