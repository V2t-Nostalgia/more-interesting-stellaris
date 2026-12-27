// SPDX-License-Identifier: MIT
#pragma once
#include <mis/mis.h>
#include "control.h"
#include <string>
#include <utility>

namespace helm::module {
// Example port, linked by the verified delivery. No extra mis_host slots.
// Subject tickets may only be used during the synchronous callback.
enum Effect { take, busy, ineligible, record, release, lane_open, lane_blocked, lane_sent, lane_done };
inline constexpr const char* effects[]{"helm43_take","helm43_busy","helm43_ineligible",
                                        "helm43_record","helm43_release","lane49_open","lane49_blocked","lane49_sent","lane49_done"};
inline std::string condition(unsigned i) {
    if (i==75) return "lane49_chosen";
    if (i<72) return "helm43_bearing_"+std::to_string(i);
    return i==72?"helm43_owned":i==73?"helm43_bound":"helm43_selection";
}
struct Driver {
    Control control{};
    // A transient interruption must not turn an unfinished click into
    // a later retry. The current order still belongs to the simulation.
    void interrupt(bool unsent, bool hasReceipt) {
        control.suspend(true);
        auto& c=control.course;
        if (unsent && c.pending && !hasReceipt) c.launched=false;
        if (unsent) c.slowed=false;
        c.pending=false;
    }
    bool resume(const Seat& bound,const Seat& actual,bool idle,bool own) {
        if (!control.suspended || !control.driving() || control.quit ||
            !bound.same(actual) || !(idle || own)) return false;
        control.suspend(false);
        return true;
    }
    // Keep a tap queued while an owned leg can retire during UI dispatch.
    bool deferTurn(bool own, double dx, double dy) const {
        const auto& c=control.course;
        if (!own || !control.active() || c.pending || !c.count) return false;
        return (c.taps[0]==left || c.taps[0]==right) && dx*dx+dy*dy<=100.;
    }
    Button decide(bool idle,bool point,bool own,bool coast,unsigned serial,int tick,Button retry) {
        if (control.quit) return control.course.exit();
        if (coast || !control.active()) return Button::none;
        if (retry!=Button::none) return retry;
        return control.course.sample(idle,point,own,serial,tick);
    }
};
template<class Port> struct Module {
    static inline Driver driver{};
    static inline const mis_host* api{};
    static inline bool live{};
    static void begin() { driver={}; live=true; }
    static void end() { live=false; Port::detach(); driver={}; }
    static void frame(void*) { if (live) Port::poll(driver,&Driver::decide); }
    template<size_t I> static int test(mis_call* call) {
        if (!live) return 0;
        auto ref=api->scope(call);
        return ref.kind==(I==75?2u:64u) && Port::test(ref,I);
    }
    template<size_t I> static void run(mis_call* call) {
        if (!live) return;
        auto ref=api->scope(call);
        if (ref.kind==(I==take?8u:(I==lane_open||I==lane_blocked)?2u:64u)) Port::effect(ref,Effect(I));
    }
    template<size_t I> static void add_test() {
        auto name=condition(I);
        mis_word w{name.c_str(),I==75?"planet":"fleet","","Helm condition"};
        api->trigger(&w,test<I>);
    }
    template<size_t I> static void add_effect() {
        mis_word w{effects[I],I==take?"ship":(I==lane_open||I==lane_blocked)?"planet":"fleet","","Helm receipt"};
        api->effect(&w,run<I>);
    }
    static void start(const mis_host* host) {
        if (!host || host->abi!=MIS_ABI || !host->on_world || !host->each_frame ||
            !host->effect || !host->trigger || !host->scope || api) return;
        api=host;
        host->on_world(begin,end);
        host->each_frame(frame,nullptr);
        []<size_t... I>(std::index_sequence<I...>){(add_test<I>(),...);}(std::make_index_sequence<76>{});
        []<size_t... I>(std::index_sequence<I...>){(add_effect<I>(),...);}(std::make_index_sequence<9>{});
    }
};
}
