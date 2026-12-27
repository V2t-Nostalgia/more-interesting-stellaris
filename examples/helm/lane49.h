// SPDX-License-Identifier: MIT
#pragma once
#include "seat.h"
#include <vector>
namespace lane49 {
using Seat=helm::Seat;
struct Exit {
 unsigned from,to;
 double x,y,dx,dy; // local units and outward unit vector
 bool allowed; // fleet can_access_system at last scan
};
enum class State { rejected,pending,accepted,transit,arrived,replaced };
struct Trip {
 Seat seat{};
 unsigned to=~0u;
 State state=State::rejected;
 unsigned serial=~0u;
 bool tail=false;
};
std::vector<Exit> exits(Seat);
bool submit(Trip&,Seat,unsigned); // true -> issue the sync button once (950,216)
void cancel(Trip&); // withdraw only before script receipt
State poll(Trip&);
}
