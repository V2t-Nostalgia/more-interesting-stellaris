// SPDX-License-Identifier: MPL-2.0
// Included inside namespace mis in words.cpp. Serialized startup only.
namespace {
using Entry = void (*)(const mis_host*);
std::list<Entry> attempted;

std::filesystem::path module_path(HMODULE module) {
    std::wstring path(MAX_PATH,L'\0');
    for (;;) {
        auto n=GetModuleFileNameW(module,path.data(),static_cast<DWORD>(path.size()));
        if (!n) return {};
        if (n<path.size()) { path.resize(n); return path; }
        path.resize(path.size()*2);
    }
}

std::string fields(const char* params) {
    std::istringstream in(params);
    std::vector<std::string> keys;
    for (std::string key; in>>key;) keys.push_back(key);
    std::sort(keys.begin(),keys.end());
    std::string result;
    for (const auto& key:keys) result+=(result.empty()?"":" ")+key;
    return result;
}

std::string domains(uint64_t mask) {
    std::string result;
    if (mask&2) result+=" planet";
    if (mask&4) result+=" country";
    if (mask&8) result+=" ship";
    if (mask&64) result+=" fleet";
    return result;
}

bool matches(std::span<const Expected> expected,bool sync_manifest=false) {
    std::map<std::string_view,const Word*> remaining;
    for (const auto& w:*pending) remaining.emplace(w.name,&w);
    for (const auto& e:expected) {
        auto i=remaining.find(e.name);
        if (i==remaining.end()) return reject_word(std::string("extra declaration for ")+e.name);
        const Word& w=*i->second;
        remaining.erase(i);
        // Local delivery flags come from the trusted declaration, never from add().
        if (bool(w.test)!=e.trigger || bool(w.get)!=e.text ||
            ((sync_manifest || w.sync) && (e.world_effect || e.page))) {
            auto type=e.page?"page_effect":e.world_effect?"world_effect":e.trigger?"trigger":e.text?"text":"effect";
            return reject_word(w.name+" declared as "+type+", registered as "+
                               (w.test?"trigger":w.get?"text":"effect"));
        }
        if (w.scopes!=e.scopes)
            return reject_word(w.name+" declared scopes"+domains(e.scopes)+", registered"+domains(w.scopes));
        auto declared=fields(e.params), actual=fields(w.params.c_str());
        if (declared!=actual)
            return reject_word(w.name+" declared parameters ["+declared+"], registered ["+actual+"]");
    }
    if (!remaining.empty()) return reject_word("missing declaration for "+remaining.begin()->second->name);
    return true;
}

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
    if(!belongs(registering,run) || (plan && !belongs(registering,plan))){
        reject_word(std::string(spec && spec->name?spec->name:"<unnamed>")+" invalid sync callback owner");
        return;
    }
    add(spec,run,nullptr);
    if(rejected)return;
    auto& w=pending->back();
    if(w.scopes & ~script::sync_domains){reject_word(w.name+" unsupported sync scope");return;}
    if(plan && w.params.empty()){reject_word(w.name+" sync plan requires parameters");return;}
    w.sync=true;
    w.plan=plan;
}
bool register_sync(HMODULE m,Entry fn){
    auto ext=reinterpret_cast<mis_sync_entry>(GetProcAddress(m,"mis_sync_v1"));
    if(!ext)return true;
    auto dll=module_path(m),exe=module_path(nullptr);
    if(!belongs(m,fn)||!belongs(m,ext)||dll.empty()||exe.empty()||
       dll.parent_path()!=exe.parent_path()/L"mis"/L"plugins")
        return reject_word("sync entry or plugin directory does not match the loaded module");
    std::list<std::string> labels;
    std::vector<Expected> manifest;
    if(!read_words(dll,manifest,labels))return false;
    static const auto api=sources.api(item_at,sync_effect);
    struct End { ~End(){registering=nullptr;} } end;
    registering=m;
    ext(host(),&api);
    registering=nullptr;
    if(rejected)return false;
    bool sync=false;
    for(const auto& w:*pending){
        if(w.get || (!w.sync && (w.scopes!=2 || !belongs(m,w.test))))
            return reject_word(w.name+" must be a sync effect or a planet trigger owned by this plugin");
        sync|=w.sync;
    }
    if(!sync)return reject_word("no sync effect registered");
    return matches(manifest,true);
}
#endif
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
        plugin=module_path(static_cast<HMODULE>(image)).filename().string();
        fn(host());
        if (image && !rejected) {
            auto module=static_cast<HMODULE>(image);
            auto extend=reinterpret_cast<mis_language_entry>(GetProcAddress(module,"mis_language_v1"));
            if (extend) {
                HMODULE owner{};
                if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                     GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,reinterpret_cast<LPCWSTR>(extend),&owner)
                     || owner!=module) return reject_word("language entry belongs to another module");
                static const mis_language_v1_api language{sizeof(mis_language_v1_api),item_at};
                extend(host(),&language);
            }
#ifdef MIS_LANGUAGE_SOURCE
            if(!register_sync(module,fn))return false;
#endif
        }
        if (rejected) return false;
        return (!committed && expected.empty()) || matches(expected);
    };
    bool ok=false;
    try {
#ifdef MIS_WITH_life
        ok=life::stage(fn) && call() && life::valid();
#else
        ok=call();
#endif
    } catch (...) {
        ok=false;
        try { reject_word("exception while collecting plugin declarations"); } catch (...) {}
    }
    pending=nullptr;
#ifdef MIS_WITH_life
    const bool scoped=ok && life::staged_world();
#else
    constexpr bool scoped=false;
#endif
    // Only trusted delivery can classify a local action. Never fence simulation.
    if (ok) for (const auto& e:expected) if (e.world_effect || e.page) {
        auto i=std::find_if(batch.begin(),batch.end(),[&](const Word& w){return w.name==e.name;});
        if (!scoped || i==batch.end() || !i->run) {
            ok=reject_word(std::string(e.name)+" declared as "+(e.page?"page_effect":"world_effect")+
                           " requires an effect and a world subscription");
            break;
        }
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
    else if (!rejected) diagnostic(("Rolled back "+plugin+" during registration or binding").c_str());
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
