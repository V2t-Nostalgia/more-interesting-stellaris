// SPDX-License-Identifier: MIT
#define MIS_BUILD_PLUGIN
#include <mis/mis.h>

namespace {
constexpr mis_script eligible{"fleet", MIS_TRIGGER, "convoy_eligible = yes"};
constexpr mis_script grant{"fleet", MIS_EFFECT, "convoy_grant = yes"};
constexpr mis_word word{"convoy_resupply", "fleet", "", "sim: Supply an eligible fleet once."};
mis_host api{};
const mis_script_handle *ready, *supply;

void resupply(mis_call* call) {
    const auto fleet = api.scope(call);
    if (api.alive(fleet) && api.test(fleet, ready))
        api.run(fleet, supply);
}
}

extern "C" void mis_plugin(const mis_host* host) {
    if (!host || host->abi != MIS_ABI || !host->effect || !host->scope ||
        !host->compile || !host->alive || !host->test || !host->run) return;
    ready = host->compile(&eligible);
    supply = host->compile(&grant);
    if (!ready || !supply) return;
    api = *host;
    api.effect(&word, resupply);
}
