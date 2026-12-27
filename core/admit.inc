// SPDX-License-Identifier: MPL-2.0
// Included inside namespace mis in words.cpp. Serialized startup only.
namespace {
using Entry = void (*)(const mis_host*);
std::list<Entry> attempted;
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
