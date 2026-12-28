#include "files/view.h"
#include "life/bind.h"
#include "media/provider.h"
#include "text/bind.h"
#include "refs/bind.h"
#include "script/provider.h"
// SPDX-License-Identifier: MPL-2.0
#include "profile.h"
#include "sources.h"
#include "words.h"
#include "services.h"
#include <windows.h>
#include <algorithm>
#include <fstream>
#include <vector>

#include "planet_start.inc"
namespace mis {
namespace files { bool idle_for_stop() noexcept; }
namespace refs { bool idle_for_stop() noexcept; }
namespace life { bool stop_startup() noexcept; }
namespace media { bool stop_startup() noexcept; }
namespace text { bool stop_startup() noexcept; }
namespace fs = std::filesystem;
namespace {
fs::path root;

bool swap_load(Load expected, Load next) {
    DWORD previous, unused;
    auto slot = engine.template_table;
    if (!VirtualProtect(slot, sizeof(Slot), PAGE_READWRITE, &previous)) return false;
    auto old = InterlockedCompareExchangePointer(slot, reinterpret_cast<Slot>(next),
                                                reinterpret_cast<Slot>(expected));
    VirtualProtect(slot, sizeof(Slot), previous, &unused);
    return old == reinterpret_cast<Slot>(expected);
}

uintptr_t after_templates(void* database, uintptr_t flags, uintptr_t a, uintptr_t b) {
    auto result = engine.template_load(database, flags, a, b);
    if (swap_load(after_templates, engine.template_load)) {
        try {
            register_words();
        } catch (...) {
            diagnostic("registration failed");
        }
    }
    return result;
}

// Startup failure only. Owner thread, outside prepare(), before world activation.
// A failed attempt retains all dependencies not yet released. Never poll here.
thread_local bool pending_stop=false, draining=false;
bool stop_services() noexcept {
    if (draining) return false;
    services::close_admission();
    pending_stop=draining=true;
    const bool ok=true
#ifdef MIS_WITH_files
        && files::idle_for_stop()
#endif
#ifdef MIS_WITH_refs
        && refs::idle_for_stop()
#endif
#ifdef MIS_WITH_life
        && life::stop_startup()
#endif
#ifdef MIS_WITH_text
        && text::stop_startup()
#endif
#ifdef MIS_WITH_media
        && media::stop_startup()
#endif
#ifdef MIS_WITH_script
        && script::reset()
#endif
        ;
    if (ok) {
#ifdef MIS_WITH_refs
        refs::stop();
#endif
#ifdef MIS_WITH_files
        files::stop();
#endif
        pending_stop=false;
    }
    draining=false;
    return ok;
}
void abort_startup(const char* reason) {
    const bool done=stop_services();
    diagnostic(reason);
    diagnostic(done ? "startup services drained" : "startup cleanup pending; retain providers");
}

bool load_plugins(const Inputs& input) {
    for(const auto& p:input.packages){
        bool committed=false;
        if(!admit(p.entry,p.declarations,p.image,&committed) || !committed ||
           !sources.bind(p.image,p.entry))return false;
        diagnostic(("committed "+p.capability).c_str());
    }
    return true;
}
}

bool retry_startup_stop() noexcept {
    return pending_stop && !draining && stop_services();
}

void diagnostic(const char* message) {
    std::ofstream(root / "mis.log", std::ios::app) << message << '\n';
}

extern "C" __declspec(dllexport) void mis_start() noexcept {
    if (services::closed()) return;
    static bool attempted=false;
    if(attempted)return;
    attempted=true;
    wchar_t path[MAX_PATH];
    DWORD size = GetModuleFileNameW(nullptr, path, MAX_PATH);
    if (!size || size >= MAX_PATH) return;
    try {
        root = fs::path(path).parent_path();
        engine = verify(path);
    } catch (...) {
        diagnostic("MIS disabled: no matching profile");
        return;
    }
    try {
        auto selected=select_packages();
        if(!selected){diagnostic("no valid selection");return;}
        const bool requested=std::any_of(selected->packages.begin(),selected->packages.end(),
            [](const Package& p){return !p.declarations.empty();});
        if(!sources.prepare(*selected)){abort_startup("provider preparation failed");return;}
        if(requested && !planet_start::prepare()){abort_startup("script source unavailable");return;}
        (void)host();
        if(!load_plugins(*selected)){abort_startup("publisher admission failed");return;}
        if(finish_plugins()!=requested){abort_startup("publisher registration mismatch");return;}
        if(requested && !swap_load(engine.template_load,after_templates)){
            abort_startup("MIS disabled: template loader changed");return;
        }
        if(!sources.attach()){abort_startup("provider subscription failed");return;}
        planet_start::admitted=requested;
    } catch (...) {
        abort_startup("MIS disabled: plugin initialization failed");
    }
}
}
