// SPDX-License-Identifier: MIT
#define MIS_BUILD_PLUGIN
#include <mis/mis.h>
#include <string>

namespace {
const mis_host* api;
mis_ref greeted{};
std::string greeting;

void hello(mis_call* call) {
    const char* text = api->arg(call, "message");
    if (!text || !*text) {
        api->log(call, "mis_hello requires a message");
        return;
    }
    greeted = api->scope(call);
    greeting = text;
}

int matches(mis_call* call) {
    const auto planet = api->scope(call);
    const char* text = api->arg(call, "message");
    return text && planet.kind == greeted.kind && planet.id == greeted.id && greeting == text;
}
}

void mis_plugin(const mis_host* host) {
    if (host->abi != MIS_ABI) return;
    api = host;
    const mis_word say{"mis_hello", "planet", "message:string",
                       "Local demo. Remember the last greeting and its planet."};
    const mis_word check{"mis_is_hello", "planet", "message:string",
                         "Local demo. Does this greeting match on this planet?"};
    api->effect(&say, hello);
    api->trigger(&check, matches);
}
