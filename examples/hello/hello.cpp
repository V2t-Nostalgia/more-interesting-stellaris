// SPDX-License-Identifier: MIT
#define MIS_BUILD_PLUGIN
#include <mis/mis.h>
#include <string>

namespace {
const mis_host* api;
std::string greeting;

void hello(mis_call* call) {
    const char* text = api->arg(call, "message");
    if (!text || !*text) {
        api->log(call, "mis_hello requires a message");
        return;
    }
    if (api->scope(call).kind != 2) return;
    greeting = text;
}

int matches(mis_call* call) {
    const auto planet = api->scope(call);
    const char* text = api->arg(call, "message");
    return planet.kind == 2 && text && *text && greeting == text;
}
}

void mis_plugin(const mis_host* host) {
    if (!host || host->abi != MIS_ABI || !host->effect || !host->trigger ||
        !host->scope || !host->arg || !host->log) return;
    api = host;
    const mis_word say{"mis_hello", "planet", "message:string",
                       "Local demo. Remember the last greeting across all planets."};
    const mis_word check{"mis_is_hello", "planet", "message:string",
                         "Local demo. Does this match the last greeting on any planet?"};
    api->effect(&say, hello);
    api->trigger(&check, matches);
}
