// SPDX-License-Identifier: MIT
#pragma once
#include "passage.h"
#include "control.h"
#include "lane.h"
namespace helm::passage {
// Policy supplied by the author, independent of simulation speed and camera.
// Sample policy: one unit of lateral steering resolution at the exit.
inline Mouth byResolution(const lane::Exit& e,unsigned divisions) {
    if(divisions<=2)return {};
    const double w=std::hypot(e.x,e.y)*std::tan(std::acos(-1.)/divisions);
    return {e.from,e.to,{e.x,e.y},{e.dx,e.dy},w,w+w};
}
struct Crossing {
    Flight flight;
    lane::Trip trip;
    unsigned requested=Seat::invalid,returnFrom=Seat::invalid;
    bool attached=false;
    void observe(Seat ship,Position position,int tick,unsigned& hint,bool underWay) {
        const auto next=flight.step(ship,position,tick,hint);
        if(underWay && next!=Seat::invalid && !trip.seat.valid() && requested==Seat::invalid)
            requested=next;
    }
    // Consume once, including a refusal. The native port checks permission again.
    template<class Submit>
    bool dispatch(Seat ship,Submit submit) {
        if(requested==Seat::invalid||trip.seat.valid())return false;
        const auto dest=requested;
        requested=Seat::invalid;
        return flight.seat.same(ship)&&submit(trip,ship,dest);
    }
    bool arriving(const Seat& actual) const {
        return trip.state==lane::State::arrived&&trip.seat.arrived(actual,trip.to);
    }
    // Only after the destination camera succeeds. Keep the original return view.
    void attachedAtDestination() {
        attached=true;
        returnFrom=trip.seat.system;
        flight={};
    }
    // Caller must first match the live order and queue to the accepted receipt.
    bool continueTail(Control& c,const Seat& actual,const Leg& leg,int tick) {
        if(!attached||!arriving(actual)||!trip.tail||!c.active()||
           !leg.action||actual.world!=leg.world||leg.system!=actual.system||
           leg.ship!=actual.ship||leg.fleet!=actual.fleet||trip.serial==Seat::invalid)return false;
        const bool slow=c.course.slowed;
        c.course={};c.course.slowed=slow;c.course.keys.enter(true);c.course.launched=true;
        c.course.issued=tick;c.captured=0;
        requested=Seat::invalid;attached=false;trip={};
        return true;
    }
    bool resume(Control& control,const Seat& actual,bool idle) {
        if(!attached||!arriving(actual)||trip.tail||!idle||!control.driving()||control.quit)return false;
        auto held=control.course.keys.down;
        const bool slow=control.course.slowed;
        control.course={};control.course.slowed=slow;
        control.course.keys.enter(true);
        control.course.keys.down=control.suspended?0u:held;
        requested=Seat::invalid;
        attached=false;
        trip={};
        return true;
    }
};
}
