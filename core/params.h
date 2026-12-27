/* SPDX-License-Identifier: MIT */
#pragma once
#include <mis/items.h>
#include <vector>
#include <string>
namespace mis {
struct Param {
    std::string key, value, location, op;
    uint32_t token{};
    bool named{}, block{};
    std::vector<Param> children;
};
using Params = std::vector<Param>;
}
