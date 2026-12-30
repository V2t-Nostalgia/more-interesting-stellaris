// SPDX-License-Identifier: MPL-2.0
#pragma once
#include "words.h"
#include "planet_start.h"
#include <map>
#include <filesystem>
#include <vector>
namespace catalog {
struct Controls {
 std::filesystem::path root;
 std::string resource,bytes;
 bool loaded{},verified{};
};
inline std::vector<Controls> controls;
struct Service {
 std::filesystem::path image;
 std::string hash;
 using Start=bool(*)(const wchar_t*,const wchar_t*,uint32_t);
 using Stop=void(*)();
 enum State { Offline, Running } state{Offline};
 uint32_t audience{}; // Last attempted audience, including failed starts.
 Start start{}; Stop stop{};
};
inline std::vector<Service> auxiliaries;
void refresh_services(uint32_t) noexcept;
uint32_t current_audience(uint64_t) noexcept;
void enter_services(uint32_t,uint64_t) noexcept;
void leave_services() noexcept;
inline bool movie{},active{};
inline std::filesystem::path user;
inline std::vector<mis::planet_start::Publisher> scripts;
void revoke_movie() noexcept;
bool start_movie(uint64_t) noexcept;
bool stop_movie(uint64_t) noexcept;
bool current_movie(const void*,uint64_t) noexcept;
}
