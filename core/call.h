// SPDX-License-Identifier: MIT
#pragma once
#include <mis/mis.h>
#include <map>
#include <string>
struct Arguments {
    std::map<std::string, std::string, std::less<>> values;
    std::string location;
};

struct mis_call {
    mis_ref ref;
    const Arguments& args;
};

