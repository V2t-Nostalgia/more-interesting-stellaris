// SPDX-License-Identifier: MPL-2.0
// Included inside namespace mis in words.cpp. Serialized startup only.
namespace {
using Entry = void (*)(const mis_host*);
std::list<Entry> attempted;
#ifdef MIS_LANGUAGE_SOURCE
thread_local HMODULE registering{};
bool belongs(HMODULE module,auto fn){
    HMODULE owner{};
    return fn && GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
        GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,reinterpret_cast<LPCWSTR>(fn),&owner)
        && owner==module;
}
void sync_effect(const mis_word* spec,mis_plan_fn plan,Run run){
    if(!registering || !pending)return;
    if(!belongs(registering,run) || (plan && !belongs(registering,plan))){rejected=true;return;}
    add(spec,run,nullptr);
    if(rejected)return;
    auto& w=pending->back();
    if((w.scopes & ~script::sync_domains) || (plan && w.params.empty())){rejected=true;return;}
    w.sync=true;
    w.plan=plan;
}
bool register_sync(HMODULE m,Entry fn){
    auto ext=reinterpret_cast<mis_sync_entry>(GetProcAddress(m,"mis_sync_v1"));
    if(!ext)return true;
    namespace fs=std::filesystem;
    wchar_t dll[MAX_PATH]{},exe[MAX_PATH]{};
    auto n=GetModuleFileNameW(m,dll,MAX_PATH),k=GetModuleFileNameW(nullptr,exe,MAX_PATH);
    if(!belongs(m,fn)||!belongs(m,ext)||!n||!k||n>=MAX_PATH||k>=MAX_PATH ||
       fs::path(dll).parent_path()!=fs::path(exe).parent_path()/L"mis"/L"plugins")return false;
    std::ifstream manifest(fs::path(dll).concat(L".words"));
    if(!manifest)return false;
    static const auto api=sources.api(item_at,sync_effect);
    struct End { ~End(){registering=nullptr;} } end;
    registering=m;
    ext(host(),&api);
    registering=nullptr;
    std::string line;
    bool sync=false;
    for(auto& w:*pending){
        if(w.get || (!w.sync && (w.scopes!=2 || !belongs(m,w.test))))return false;
        auto row=std::string(w.sync?"effect ":"trigger ")+w.name+" "+w.declared+"|"+w.params;
        if(row.find_first_of("\r\n")!=row.npos || !std::getline(manifest,line) || line!=row)return false;
        sync|=w.sync;
    }
    return sync && !std::getline(manifest,line) && manifest.eof();
}
#endif
bool matches(std::span<const Expected> expected) {
    if (expected.empty()) return true;
    if (pending->size()!=expected.size()) return false;
    for (const auto& w:*pending) {
        if (std::none_of(expected.begin(),expected.end(),[&](const Expected& e){
            return w.name==e.name && bool(w.test)==e.trigger && bool(w.get)==e.text &&
                   w.scopes==e.scopes && w.params==e.params;
        })) return false;
    }
    return true;
}
}
bool admit(Entry fn, std::span<const Expected> expected, [[maybe_unused]] void* image, bool* committed) {
    if(committed)*committed=false;
    if (services::closed() || !fn || !collecting || pending ||
        std::find(attempted.begin(),attempted.end(),fn)!=attempted.end()) return false;
    attempted.push_back(fn);
    std::list<Word> batch;
    pending=&batch;
    rejected=false;
    auto call=[&] {
        fn(host());
        if (image && !rejected) {
            auto module=static_cast<HMODULE>(image);
            auto extend=reinterpret_cast<mis_language_entry>(GetProcAddress(module,"mis_language_v1"));
            if (extend) {
                HMODULE owner{};
                if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                     GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,reinterpret_cast<LPCWSTR>(extend),&owner)
                     || owner!=module) return false;
                static const mis_language_v1_api language{sizeof(mis_language_v1_api),item_at};
                extend(host(),&language);
            }
#ifdef MIS_LANGUAGE_SOURCE
            if(!register_sync(module,fn)){diagnostic("sync declaration rejected");return false;}
#endif
        }
        if (rejected) return false;
        if (matches(expected) && (!committed || !expected.empty() || batch.empty())) return true;
        diagnostic("declared words mismatch");
        return false;
    };
    bool ok=false;
    try {
#ifdef MIS_WITH_life
        ok=life::stage(fn) && call() && life::valid();
#else
        ok=call();
#endif
    } catch (...) { ok=false; }
    pending=nullptr;
#ifdef MIS_WITH_life
    const bool scoped=ok && life::staged_world();
#else
    constexpr bool scoped=false;
#endif
    // Only trusted delivery can classify a local action. Never fence simulation.
    if (ok) for (const auto& e:expected) if (e.world_effect || e.page) {
        auto i=std::find_if(batch.begin(),batch.end(),[&](const Word& w){return w.name==e.name;});
        if (!scoped || i==batch.end() || !i->run) { ok=false; break; }
        if (e.page && !e.world_effect) { ok=false; break; }
        i->world_effect=true;
        i->page=e.page;
    }
#ifdef MIS_WITH_text
    // Only a committed batch exposes the receipt. A rejected first DLL must
    // not reserve the name or keep a world subscription.
    if (ok) for (auto& w:batch) if (w.get) {
        w.registration=text::approve(image,fn,w.name,w.scopes,w.get);
        if (!w.registration) { ok=false; break; }
    }
#endif
#if defined(MIS_INSTALLED) && defined(MIS_LANGUAGE_SOURCE)
    // A failed provider binding must discard both words and world callbacks.
    if(ok && committed && image && !sources.bind(static_cast<HMODULE>(image),fn))ok=false;
#endif
#ifdef MIS_WITH_life
    life::commit(ok);
#endif
    if (ok) {
        for(auto& word:batch) {
            word.publisher=fn;
        }
        words.splice(words.end(),batch);
        if(committed)*committed=true;
    }
    else diagnostic("registration rolled back");
    return true; // Retain first reference, even on rejection. No rejected callbacks.
}


bool finish_plugins() {
    if (!collecting || pending) return false;
    const bool scripts=has_words();
#ifdef MIS_WITH_life
    const bool subscribed=life::seal();
#else
    constexpr bool subscribed=false;
#endif
    if (words.empty() && !subscribed) diagnostic("no active registrations");
    return scripts;
}
