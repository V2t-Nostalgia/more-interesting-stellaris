// SPDX-License-Identifier: MIT
#pragma once
#include <cstdint>
#include <vector>
namespace media39 {
struct Player;
enum class State { waiting, frame, ended, failed };
struct Frame {
    const unsigned char* rgba;
    std::uint64_t pts_us, clock_us; // cumulative across loops
    std::uint64_t sent_us, qpc_us, device_us;
    float gain;
};
using Bytes=std::vector<unsigned char>;
Player* open(Bytes&&, bool loop, float gain) noexcept;
State latest(Player*, Frame&, float gain) noexcept;
void visible(Player*) noexcept;
void stop(Player*&) noexcept;
}
