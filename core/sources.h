// SPDX-License-Identifier: MPL-2.0
#pragma once
#include <windows.h>
#include <language_source.h>
#include "planet_start.h"
#include "profile.h"
#include <vector>
#include <map>
namespace mis {
// Internal C++ provider contract. Both images use the same MSVC runtime.
// Borrowed inputs live for the process. The engine has already been verified.
struct Package {
    std::string capability;
    std::filesystem::path path;
    std::string digest, words;
    std::vector<Expected> declarations;
    HMODULE image{};
    life::Entry entry{};
};
struct Inputs {
    std::filesystem::path user, installation;
    std::map<std::string,std::vector<std::filesystem::path>> requests;
    std::vector<Package> packages;
};
const Inputs* select_packages() noexcept;
namespace anchor {
    void loaded(HMODULE);
    bool accept() noexcept;
}
struct Sources {
    decltype(&planet_start::verified_sources) session;
    decltype(&language::api) api;
    decltype(&language::record) record;
    decltype(&language::forget) forget;
    decltype(&language::invoke) invoke;
    bool (*prepare)(const Inputs&) noexcept;
    bool (*attach)() noexcept;
    bool (*bind)(HMODULE,life::Entry) noexcept;
    explicit operator bool()const noexcept {
        return session && api && record && forget && invoke && prepare && attach && bind;
    }
};
using Supply=bool(*)(const Engine&,Sources&) noexcept;
inline Sources sources{};
}
