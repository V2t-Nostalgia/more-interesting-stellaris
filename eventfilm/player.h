// SPDX-License-Identifier: MIT
#pragma once
#include <cstdint>
#include <vector>
#include <format>
#include <string>
#include <mis/range.h>
namespace media39 {
void log_line(std::string message) noexcept;
template<class... Args>
void report(std::format_string<Args...> fmt, Args&&... args) noexcept {
    try { log_line(std::format(fmt,std::forward<Args>(args)...)); } catch(...) {}
}
struct Player;
enum class State { waiting, frame, ended, failed };
struct Frame {
    const unsigned char* rgba;
    std::uint64_t pts_us, clock_us; // cumulative across loops
    std::uint64_t sent_us, qpc_us, device_us;
    float gain;
};
using Bytes=std::vector<unsigned char>;
using mis::files::Range;
Player* open(Range, const char* path, bool loop, float gain, std::uint32_t& width, std::uint32_t& height) noexcept;
State latest(Player*, Frame&, float gain) noexcept;
void visible(Player*) noexcept;
void stop(Player*&) noexcept;
}
