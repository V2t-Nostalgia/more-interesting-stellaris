// SPDX-License-Identifier: MIT
#define MIS_BUILD_PLUGIN
#include "spatial_words.h"
#include "spatial_provider.h"

#ifdef MIS_CAMERA_LOCAL
namespace camera::local {
bool active() noexcept;
void frame() noexcept;
void invalidate() noexcept;
bool facing(spatial::Subject, spatial::Subject&, float&) noexcept;
}
#endif

#ifdef MIS_CAMERA_MCP
#include "studio.h"
namespace studio = camera::spatial::studio;
#endif
namespace {
namespace script = camera::spatial::script;
void enter() { script::live = true; }
void leave() {
#ifdef MIS_CAMERA_MCP
    studio::reset(true);
#endif
    script::live = false;
    script::player.leave();
#ifdef MIS_CAMERA_LOCAL
    camera::local::invalidate();
#endif
}
void stop(mis_call*) {
    if (script::live) script::player.stop();
}
void frame(void*) {
    if (!script::live) return;
    script::frame();
#ifdef MIS_CAMERA_MCP
    studio::frame();
#endif
#ifdef MIS_CAMERA_LOCAL
    camera::local::frame();
#endif
}
}

extern "C" void mis_plugin(const mis_host* h) {
    if (!h || h->abi != MIS_ABI || !h->effect || !h->scope || !h->arg ||
        !h->log || !h->on_world || !h->each_frame || script::api) return;
    static const mis_word cancel{"mis_camera_stop", script::scopes, "",
                                 "Stop the local movie and restore the view."};
    h->on_world(enter, leave);
    h->each_frame(frame, nullptr);
    h->effect(&cancel, stop);
#ifdef MIS_CAMERA_LOCAL
    script::facing = camera::local::facing;
#else
    script::facing = [](auto s, auto& body, float& angle) noexcept {
        return camera::spatial::provider::source().heading(s, body, angle);
    };
#endif
#ifdef MIS_CAMERA_MCP
    script::bind(h, studio::occupied);
#elif defined(MIS_CAMERA_LOCAL)
    script::bind(h, camera::local::active);
#else
    script::bind(h, nullptr);
#endif
}
