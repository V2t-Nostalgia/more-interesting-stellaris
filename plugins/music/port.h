// SPDX-License-Identifier: MIT
#pragma once
// Private build contract. All calls are local to the game thread.
namespace playlist {
enum class State { stopped, paused, playing, unavailable };
struct Port {
    State (*state)();
    bool (*select)(const char*,float,float);
    bool (*toggle)();
    bool (*stop)();
    bool (*advance)();
    void (*hold_gap)(bool);
};
}
#ifndef PLAYLIST_EXPORT
#define PLAYLIST_EXPORT __declspec(dllimport)
#endif
extern "C" PLAYLIST_EXPORT const playlist::Port* playlist_port();
