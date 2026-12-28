// SPDX-License-Identifier: MPL-2.0
#pragma once
#include <windows.h>
#include <language_source.h>
#include "planet_start.h"
#include "profile.h"
#include <vector>
namespace mis {
// Internal C++ provider contract. Both images use the same MSVC runtime.
// Borrowed inputs live for the process. The engine has already been verified.
struct Inputs {
    struct Service {std::filesystem::path image; std::string hash;};
    std::vector<Service> services;
    std::filesystem::path user, controls_root;
    std::string controls, resource, stream, suffix;
    std::vector<std::string> directories;
    std::vector<std::filesystem::path> roots;
    std::vector<planet_start::Publisher> scripts;
    bool movie{};
};
struct Sources {
    decltype(&planet_start::verified_sources) script;
    decltype(&language::api) api;
    decltype(&language::record) record;
    decltype(&language::forget) forget;
    decltype(&language::invoke) invoke;
    bool (*connect)() noexcept;
    bool (*attach)() noexcept;
    bool (*bind)(HMODULE) noexcept;
    bool (*present)(HMODULE,life::Entry) noexcept;
    explicit operator bool()const noexcept {
        return script && api && record && forget && invoke && connect && attach && bind && present;
    }
};
using Supply=bool(*)(const Engine&,const Inputs&,Sources&) noexcept;
inline Sources sources{};
}
