// SPDX-License-Identifier: MIT
#pragma once
#include "seat.h"
#include <vector>
namespace helm {
// One synchronous every_owned_ship traversal per Take. Keep values, never tickets.
struct Members {
    std::vector<Seat> rows;
    Seat choice{};
    bool picking{};
    void begin() { rows.clear(); picking=false; }
    bool add(Seat s, unsigned total) {
        if (!s.valid() || !total || rows.size()>=total) return false;
        // Only a second traversal of the same roster can confirm a choice.
        if (rows.empty() && (choice.world!=s.world || choice.fleet!=s.fleet || choice.system!=s.system))
            choice={};
        if (!rows.empty()) {
            auto a=rows.front();
            if (s.world!=a.world || s.fleet!=a.fleet || s.system!=a.system) return false;
        }
        for (auto a:rows) if (s.ship==a.ship) return false;
        rows.push_back(s);
        if (rows.size()!=total) return false;
        for (auto a:rows) if (choice.same(a)) return true;
        bool automatic=total==1 && !choice.valid();
        choice=rows.front();
        picking=!automatic;
        return automatic;
    }
    void step(bool next) {
        if (!picking) return;
        for (std::size_t i=0;i<rows.size();++i)
            if (choice.same(rows[i])) {
                choice=rows[(i+(next?1:rows.size()-1))%rows.size()];
                return;
            }
    }
};
}
