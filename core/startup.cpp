#ifdef MIS_FILM_SOURCE
#include "media/film.h"
#endif
#include "files/view.h"
#include "life/bind.h"
#ifdef MIS_FRAME_SOURCE
#include "life/frame_source.h"
#if !defined(MIS_WITH_life) || defined(MIS_PLANET_START) || defined(MIS_PAGE_START) || defined(MIS_FILM_SOURCE)
#error A frame source requires exclusive ownership of life
#endif
#endif
#include "media/provider.h"
#include "text/bind.h"
#include "refs/bind.h"
#include "script/provider.h"
// SPDX-License-Identifier: MPL-2.0
#include "profile.h"
#include "word_file.h"
#include "words.h"
#include "services.h"
#include <windows.h>
#include <algorithm>
#include <fstream>
#include <vector>

#if defined(MIS_PAGE_START)
#if defined(MIS_PLANET_START) || !defined(MIS_WITH_life) || !defined(MIS_WITH_text) || !defined(MIS_WITH_media) || !defined(MIS_JOINT_VIEWS)
#error A single verified owner and all three presentation services are required
#endif
#include "page_start.inc"
#endif
#ifdef MIS_PLANET_START
#if !defined(MIS_WITH_life) || !defined(MIS_WITH_refs) || !defined(MIS_WITH_script)
#error Planet startup requires life, refs and script
#endif
#include "planet_start.h"
#ifdef MIS_INSTALLED
#include "sources.h"
#endif
#include "planet_start.inc"
#endif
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

#ifdef MIS_FILM_SOURCE
thread_local bool film_ready{};
bool subscribe_film() noexcept {
#ifdef MIS_INSTALLED
    return sources.attach();
#else
    return media::film::attach();
#endif
}
bool load_plugins(std::span<const media::film::Publisher> rows) {
    const auto dir=root/"mis"/"plugins";
    if(rows.empty())return false;
    std::vector<fs::path> paths;
#ifndef MIS_INSTALLED
    std::vector<std::vector<Expected>> declarations(rows.size());
#endif
    bool companion=false;
    [[maybe_unused]] bool scripts=false;
    for(const auto& row:rows){
        const auto name=row.file;
        if(!row.approve || name.size()<5 || name.size()>255 || !name.ends_with(L".dll") ||
           name.substr(0,name.size()-4).find_first_not_of(
              L"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-")!=name.npos)return false;
        for(const auto& path:paths){
            auto order=CompareStringOrdinal(path.filename().c_str(),-1,name.data(),int(name.size()),TRUE);
            if(!order || order==CSTR_EQUAL)return false;
        }
        auto path=dir/name;
        if(!row.approve(path.c_str()))return false;
        if(row.companion){
            if(companion || !row.declarations.empty())return false;
            companion=true;
        }else{
#ifdef MIS_INSTALLED
            if(row.declarations.empty())return false;
#else
            if(!read_words(path,declarations[paths.size()]))return false;
#endif
            scripts=true;
        }
        paths.push_back(std::move(path));
    }
#ifdef MIS_PAGE_START
    if(companion!=page_start::source.movies || scripts!=page_start::source.pages)return false;
#elif defined(MIS_PLANET_START)
    if(!companion && !scripts)return false;
#else
    if(!companion)return false;
#endif
    for(size_t i=0;i<paths.size();++i){
        const auto& path=paths[i];
        const auto& row=rows[i];
        if(!row.approve(path.c_str()))return false;
        auto module=LoadLibraryExW(path.c_str(),nullptr,
            LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);
        if(!module)return false;
        auto init=reinterpret_cast<life::Entry>(GetProcAddress(module,"mis_plugin"));
        HMODULE owner{};
        wchar_t loaded[MAX_PATH];
        auto size=GetModuleFileNameW(module,loaded,MAX_PATH);
#ifdef MIS_INSTALLED
        auto batch=row.declarations;
#else
        auto& batch=declarations[i];
#endif
        bool committed=false;
        if(!init || !size || size>=MAX_PATH || path!=loaded ||
           !GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
              GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,reinterpret_cast<LPCWSTR>(init),&owner) ||
           owner!=module || !admit(init,batch,module,&committed)){
            FreeLibrary(module);
            return false;
        }
        if(!committed || (row.bind && !row.bind(module,init)))return false;
        if(row.companion){
#ifdef MIS_PAGE_START
            film_ready=media::film::join_page(module,init,page_start::source.verify_film(module));
#else
#ifdef MIS_INSTALLED
            film_ready=sources.bind(module);
#else
            film_ready=media::film::bind_plugin(module);
#endif
#endif
            if(!film_ready)return false;
        }
    }
    return true;
}

#else
void load_plugins() {
    auto dir = root / "mis" / "plugins";
    if (!fs::exists(dir)) return;
    std::vector<fs::path> paths;
    for (const auto& file : fs::directory_iterator(dir))
        if (file.is_regular_file() && file.path().extension() == L".dll")
            paths.push_back(file.path());
    std::sort(paths.begin(), paths.end());
    for (const auto& path : paths) {
        std::vector<Expected> batch;
        if(!read_words(path,batch)){diagnostic("missing or invalid plugin declarations");continue;}
        auto module = LoadLibraryExW(path.c_str(), nullptr,
            LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);
        auto init = module ? GetProcAddress(module, "mis_plugin") : nullptr;
        if (init) {
            if (!admit(reinterpret_cast<void (*)(const mis_host*)>(init),batch,module)) FreeLibrary(module);
        }
        else {
            diagnostic("plugin entry unavailable");
            if (module) FreeLibrary(module);
        }
    }
}
#endif
}

bool retry_startup_stop() noexcept {
    return pending_stop && !draining && stop_services();
}

void diagnostic(const char* message) {
    std::ofstream(root / "mis.log", std::ios::app) << message << '\n';
}

extern "C" __declspec(dllexport) void mis_start() noexcept {
    if (services::closed()) return;
#if defined(MIS_PLANET_START) || defined(MIS_PAGE_START) || defined(MIS_FILM_SOURCE) || defined(MIS_FRAME_SOURCE)
    static bool attempted=false;
    if(attempted)return;
    attempted=true;
#endif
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
#ifdef MIS_PLANET_START
#ifdef MIS_FILM_SOURCE
        // Freeze one reviewed selection before either provider owns lifecycle.
        const auto selected=media::film::verified_publishers();
        if(selected.empty()){diagnostic("no selected publishers");return;}
        bool movie=false, requested=false;
        for(const auto& row:selected){
            movie |= row.companion;
            requested |= !row.companion;
        }
        const bool prepared=requested && planet_start::prepare();
        if(requested && !prepared){abort_startup("script source unavailable");return;}
#else
        const bool prepared=planet_start::prepare();
#endif
#ifdef MIS_JOINT_VIEWS
        if(prepared && !planet_start::open_views()){
            abort_startup("joint presentation unavailable");
            return;
        }
#endif
#endif
#ifdef MIS_PAGE_START
        if(!page_start::prepare()){
            abort_startup("page source unavailable");
            return;
        }
#endif
#if defined(MIS_FILM_SOURCE) && !defined(MIS_PAGE_START)
#ifdef MIS_PLANET_START
        if(movie)
#endif
        if(!
#ifdef MIS_INSTALLED
            sources.connect()
#else
            media::film::verified_connect()
#endif
        ){abort_startup("film source unavailable");return;}
#endif
#ifdef MIS_FRAME_SOURCE
        const auto frames=life::verified_frames();
        if (!life::connect(nullptr,frames.install,frames.remove,frames.withdraw)) {
            abort_startup("frame source unavailable");
            return;
        }
#endif
        (void)host();  // Compose only after verify returned.
#ifdef MIS_FILM_SOURCE
#ifndef MIS_PLANET_START
        const auto selected=media::film::verified_publishers();
#endif
        if(!load_plugins(selected)){abort_startup("publisher selection rejected");return;}
#else
        load_plugins();
#endif
#if defined(MIS_PAGE_START) && defined(MIS_FILM_SOURCE)
        if (page_start::source.movies && !film_ready) {abort_startup("missing page companion");return;}
#endif
        const bool scripts = finish_plugins();
#if defined(MIS_PAGE_START) && defined(MIS_FILM_SOURCE)
        if (!page_start::source.pages) {
            if (scripts || !film_ready) {abort_startup("unexpected page registration");return;}
            page_start::admitted=true;
            if (!page_start::source.subscribe()) {
                page_start::admitted=false;
                abort_startup("film-only subscription failed");
            }
            return;
        }
#endif
#if defined(MIS_PLANET_START) && defined(MIS_FILM_SOURCE)
        if(requested!=scripts || film_ready!=movie){
            abort_startup("selected publisher did not register");return;
        }
#endif
        if (!scripts) {
#ifdef MIS_FRAME_SOURCE
            abort_startup("frame source without script publisher");
#endif
#if defined(MIS_FILM_SOURCE) && !defined(MIS_PAGE_START)
            if(!subscribe_film())abort_startup("film subscription failed");
#endif
#ifdef MIS_PAGE_START
            abort_startup("page consumer unavailable");
#endif
#ifdef MIS_PLANET_START
            if(prepared)abort_startup("planet source without active words");
#endif
            return;
        }
        else if (!swap_load(engine.template_load, after_templates)) {
            abort_startup("MIS disabled: template loader changed");
        }
#ifdef MIS_PLANET_START
        else {
#ifdef MIS_FILM_SOURCE
            if(movie && !subscribe_film()){
                abort_startup("combined film subscription failed");return;
            }
#endif
            planet_start::admitted=prepared;
        }
#elif defined(MIS_FILM_SOURCE) && defined(MIS_PAGE_START)
        else {
            page_start::admitted=true;
            if(!page_start::source.subscribe()){
                page_start::admitted=false;
                abort_startup("combined subscription failed");
            }
        }
#elif defined(MIS_FILM_SOURCE)
        else if(!subscribe_film())abort_startup("film subscription failed");
#elif defined(MIS_PAGE_START)
        else page_start::admitted=true;
#endif
    } catch (...) {
        abort_startup("MIS disabled: plugin initialization failed");
    }
}
}
