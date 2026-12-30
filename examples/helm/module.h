// SPDX-License-Identifier: MIT
#pragma once
#include <mis/mis.h>
#include "control.h"
#include <string>
#include <utility>

namespace helm::module {
// Example port, linked by the verified delivery. No extra mis_host slots.
// Subject tickets may only be used during the synchronous callback.
enum Effect { take, busy, ineligible, record, release, lane_open, lane_blocked, lane_sent, lane_done, lane_begin, lane_cursor };
inline constexpr const char* effects[]{"mis_helm_take","mis_helm_busy","mis_helm_ineligible",
                                        "mis_helm_record","mis_helm_release","mis_helm_lane_open","mis_helm_lane_blocked","mis_helm_lane_sent","mis_helm_lane_done","mis_helm_lane_begin","mis_helm_lane_cursor"};
inline constexpr const char* selection="mis_helm_selection";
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
    // The UI may observe the candidate, never veto a synchronized command.
    static int observe(mis_call* call) {
        if (live) Port::observe(api->scope(call));
        return 1;
    }
    template<size_t I> static void run(mis_call* call) {
        if (!live) return;
        auto ref=api->scope(call);
        if (ref.kind==(I==take?8u:(I==lane_open||I==lane_blocked||I==lane_cursor)?2u:64u)) Port::effect(ref,Effect(I));
    }
    template<size_t I> static void add_effect() {
        mis_word w{effects[I],I==take?"ship":(I==lane_open||I==lane_blocked||I==lane_cursor)?"planet":"fleet","","Helm receipt"};
        api->effect(&w,run<I>);
    }
    static void start(const mis_host* host) {
        if (!host || host->abi!=MIS_ABI || !host->on_world || !host->each_frame ||
            !host->effect || !host->trigger || !host->scope || api) return;
        api=host;
        host->on_world(begin,end);
        host->each_frame(frame,nullptr);
        mis_word word{selection,"fleet","","Observe fleet panel"};
        api->trigger(&word,observe);
        []<size_t... I>(std::index_sequence<I...>){(add_effect<I>(),...);}(std::make_index_sequence<std::size(effects)>{});
    }
};
}
