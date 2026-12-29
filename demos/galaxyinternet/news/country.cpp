// SPDX-License-Identifier: MIT
#define MIS_BUILD_PLUGIN
#include <mis/mis.h>

namespace {
const mis_host* api;
// Scripted localization asks about one hexadecimal digit of the event scope.
// No local audience, mutable simulation data or random selection is involved.
int matches(mis_call* call) {
    const auto ref = api->scope(call);
    const auto key = api->arg(call, "digit");
    if (ref.kind != 4 || ref.id == UINT32_MAX || !key ||
        key[0] < '0' || key[0] > '7' || !key[1] || key[2]) return 0;
    return "0123456789abcdef"[(ref.id >> (4 * (key[0] - '0'))) & 15] == key[1];
}
}
void mis_plugin(const mis_host* host) {
    if (!host || host->abi != MIS_ABI || !host->scope || !host->arg || !host->trigger) return;
    api = host;
    static const mis_word word{"gi_news_digit", "country", "digit:string",
                               "Match a digit of this news item's country."};
    host->trigger(&word, matches);
}
