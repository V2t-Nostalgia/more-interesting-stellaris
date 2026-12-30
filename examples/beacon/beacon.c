// SPDX-License-Identifier: MIT
#define MIS_BUILD_PLUGIN
#include <mis/mis.h>

/* One synchronous event in the five-slot host. Never keep a mis_call. */
static mis_ref (*scope_of)(mis_call *);
static int selected;

static void move_beacon(mis_call *call) {
    /* The event tracks the planet. Only remember whether the beacon is on. */
    selected = scope_of(call).kind == 2;
}
static int has_beacon(mis_call *call) {
    return selected && scope_of(call).kind == 2;
}
void mis_plugin(const mis_host *host) {
    static const mis_word move = {"orbit_set_beacon", "planet", "", "Activate the beacon."};
    static const mis_word test = {"orbit_has_beacon", "planet", "", "Is the beacon active? Check the planet in script."};
    if (!host || host->abi != MIS_ABI || !host->effect || !host->trigger || !host->scope) return;
    scope_of = host->scope;
    host->effect(&move, move_beacon);
    host->trigger(&test, has_beacon);
}
