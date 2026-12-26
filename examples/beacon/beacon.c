// SPDX-License-Identifier: MIT
#define MIS_BUILD_PLUGIN
#include <mis/mis.h>

/* One synchronous event in the five-slot host. Never keep a mis_call. */
static mis_ref (*scope_of)(mis_call *);
static mis_ref beacon;
static int selected;

static void move_beacon(mis_call *call) {
    beacon = scope_of(call);
    selected = beacon.kind != 0 && beacon.id != UINT32_MAX;
}
static int has_beacon(mis_call *call) {
    const mis_ref here = scope_of(call);
    return selected && here.kind == beacon.kind && here.id == beacon.id;
}
void mis_plugin(const mis_host *host) {
    static const mis_word move = {"orbit_set_beacon", "planet", "", "Mark this planet."};
    static const mis_word test = {"orbit_has_beacon", "planet", "", "Is this the marked planet?"};
    if (!host || host->abi != MIS_ABI || !host->effect || !host->trigger || !host->scope) return;
    scope_of = host->scope;
    host->effect(&move, move_beacon);
    host->trigger(&test, has_beacon);
}
