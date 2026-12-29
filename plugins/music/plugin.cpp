// SPDX-License-Identifier: MIT
#define MIS_BUILD_PLUGIN
#include <mis/mis.h>
#include "port.h"
#include <charconv>
#include <cmath>
#include <cstring>

extern "C" __declspec(dllimport) bool playlist_local(mis_ref) noexcept;

namespace {
using playlist::State;
const mis_host* api;
const playlist::Port* player;
bool live, stopped;

void release() {
    if (stopped) player->hold_gap(false);
    stopped=false;
}
void enter() { live=true; }
void leave() { release(); live=false; }
void frame(void*) {
    if (!live || !stopped) return;
    if (player->state()==State::stopped) player->hold_gap(true);
    else release();
}
bool seconds(const char* s,float& n) {
    if (!s) return true;
    auto end=s+std::strlen(s);
    auto result=std::from_chars(s,end,n);
    return result.ec==std::errc{} && result.ptr==end && std::isfinite(n) && n>=0;
}
bool local(mis_call* c) {
    return live && playlist_local(api->scope(c));
}
void play(mis_call* c) {
    if (!local(c)) return;
    const char* name=api->arg(c,"song");
    float in=0,out=0;
    if (!name || !*name || !seconds(api->arg(c,"fade_in"),in) ||
        !seconds(api->arg(c,"fade_out"),out)) {
        api->log(c,"Expected a playlist name and nonnegative fade durations");
        return;
    }
    if (player->select(name,in,out)) release();
    else api->log(c,"Cannot select this playlist entry");
}
void pause_song(mis_call* c) {
    if (local(c) && player->state()==State::playing && !player->toggle()) api->log(c,"Pause failed");
}
void resume(mis_call* c) {
    if (local(c) && player->state()==State::paused && !player->toggle()) api->log(c,"Resume failed");
}
void stop(mis_call* c) {
    if (!local(c)) return;
    if (player->state()!=State::stopped && !player->stop()) {
        api->log(c,"Stop failed");
        return;
    }
    player->hold_gap(true);
    stopped=true;
}
void next(mis_call* c) {
    if (!local(c)) return;
    if (player->advance()) release();
    else api->log(c,"No next playlist entry");
}
}
extern "C" void mis_plugin(const mis_host* h) {
    if (!h || h->abi!=MIS_ABI || !h->each_frame || !h->on_world || !h->effect ||
        !h->scope || !h->arg || !h->log || api) return;
    player=playlist_port();
    if (!player) return;
    api=h;
    h->on_world(enter,leave);
    h->each_frame(frame,nullptr);
    constexpr auto scopes="planet country fleet ship";
    static const mis_word words[]={
        {"mis_play_song",scopes,"song:scalar","Select a playlist song with optional fade_in and fade_out in seconds."},
        {"mis_pause_music",scopes,"","Pause playback."},
        {"mis_resume_music",scopes,"","Resume paused playback."},
        {"mis_stop_music",scopes,"","Stop until another selection."},
        {"mis_next_song",scopes,"","Advance the native playlist."}
    };
    void (*actions[])(mis_call*)={play,pause_song,resume,stop,next};
    for (int i=0;i<5;++i) h->effect(words+i,actions[i]);
}
