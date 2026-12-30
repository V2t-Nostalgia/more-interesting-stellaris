#include "life/bind.h"
// SPDX-License-Identifier: MPL-2.0
#include "words.h"
#ifdef MIS_WITH_life
#include "page_fill.h"
#endif
#include "services.h"
#include "text/bind.h"
#include "profile.h"
#include <algorithm>
#include <array>
#include <cstring>
#include <list>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "item_at.h"
#include "param_check.h"
#ifdef MIS_LANGUAGE_SOURCE
#include "sources.h"
#include "word_file.h"
#include "script/domains.h"
#include <fstream>
#include <filesystem>
#endif
#include <mis/language.hpp>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#if defined(MIS_WITH_life) && defined(MIS_WITH_refs) && defined(MIS_WITH_script)
#define MIS_WORD_BORROW
#include "refs/word_scope.h"
#include "life/borrow.h"
namespace mis::refs {
namespace {
PlanetWords source{};
#ifdef MIS_PLANET_START
struct Site {
    Site(script::Origin origin,const void* node,const void* scope,
         life::Entry publisher,std::string_view word) noexcept {
        if(source.sites)source.sites.enter(origin,node,scope,publisher,word);
    }
    ~Site(){if(source.sites)source.sites.leave();}
    Site(const Site&)=delete;
    Site& operator=(const Site&)=delete;
};
#endif
bool frozen{};
struct Context {
    mis_call* call;
    script::Frame frame;
    const void* scope;
    uint32_t raw;
};
thread_local Context* active_word{};
const void* checked(mis_call& c,mis_ref r) noexcept {
    auto* x=active_word;
    if(!x || x->call!=&c || life::current()!=x->frame.world ||
       !source.accepts(r.kind) || r.kind!=x->frame.subject.kind || r.id!=x->frame.subject.id) return nullptr;
    auto obj=source.resolve(x->scope,x->raw,x->frame.world);
    return life::planet::valid(r,x->raw,obj) ? obj : nullptr;
}
bool live_word(mis_call& c,mis_ref r) noexcept { return checked(c,r)!=nullptr; }
std::optional<double> read_number(mis_call& c,mis_ref r,std::string_view key) noexcept {
    auto obj=checked(c,r);
    if(!obj)return {};
    auto n=source.number(obj,key);
    return checked(c,r)==obj ? n : std::nullopt;
}
struct Enter {
    Context* previous=active_word;
    explicit Enter(Context& c) { active_word=&c; }
    ~Enter(){active_word=previous;}
};
}
bool prepare_words(PlanetWords p) noexcept {
#ifdef MIS_PLANET_START
    if(!p.sites)return false;
#endif
    if((p.ship_effects && (p.kind!=64 || !p.sites || p.number)) || (p.kind!=2 && p.kind!=64) || frozen || source.resolve || !p.resolve || !p.authorize ||
       !prepare({live_word,p.number?read_number:nullptr}))return false;
    source=p;
    return true;
}
script::Frame word_frame() noexcept {
    return active_word && life::current()==active_word->frame.world ?
        active_word->frame : script::Frame{};
}
}
#endif


namespace mis {
namespace {
using Run = void (*)(mis_call*);
using Test = int (*)(mis_call*);
using Getter=const char* (*)(mis_call*);
struct Word {
    std::string name, doc;
    uint64_t scopes;
    std::string params;
    Run run;
    Test test;
    Getter get;
    text_source::Publisher publisher{};
    uint64_t registration{};
    bool world_effect{}, page{};
#ifdef MIS_LANGUAGE_SOURCE
    bool sync{};
    mis_plan_fn plan{};
#endif
    std::string plugin{};
    bool failed{};
    Slot factory[2]{};
    Slot methods[30]{};
};
struct Factory {
    Slot* methods;
    const char* doc;
};
struct Object {
    Slot* methods;
};
struct Scope {
    Slot* methods;
    uint64_t kind;
    uint32_t id;
};
struct String {
    uint64_t flags[2];
    union { char local[16]; const char* external; };
    size_t length, capacity;
    const char* data() const { return capacity < sizeof local ? local : external; }
};

std::list<Word> words;
struct Instance {
    Word* word;
    Arguments args;
    bool positive = true;
};
std::map<Object*, Instance> instances;
bool collecting = true;
thread_local std::list<Word>* pending=nullptr;
bool rejected=false;
std::string plugin;

bool reject_word(std::string reason) {
    rejected=true;
    diagnostic(("Disabled "+plugin+" during word registration: "+reason).c_str());
    return false;
}

void add(const mis_word* spec, Run run, Test test, Getter get=nullptr) {
    if (!pending || !collecting) return;
    if (!spec || !spec->name || !*spec->name) { reject_word("missing word name"); return; }
    const std::string name=spec->name;
    if (!run && !test && !get) { reject_word(name+" has no callback"); return; }
    if (get && spec->params && *spec->params) { reject_word(name+" text cannot take parameters"); return; }
    for (const auto* group : {&words,pending})
        for (const auto& w : *group)
            if (w.name==name) { reject_word(name+" already registered by "+w.plugin); return; }
    uint64_t mask = 0;
    std::istringstream scopes(spec->scopes ? spec->scopes : "");
    for (std::string domain; scopes >> domain;) {
        if (domain == "planet") mask |= 2;
        else if (domain == "country") mask |= 4;
#ifdef MIS_WORD_BORROW
        else if (domain == "fleet" && refs::source.kind==64 && refs::source.resolve && !get) mask |= 64;
        else if (domain == "ship" && refs::source.ship_effects && run && !test && !get) mask |= 8;
#endif
        else { reject_word(name+" unsupported scope "+domain); return; }
    }
    if (!mask) { reject_word(name+" missing scope"); return; }
    pending->push_back({spec->name, spec->doc ? spec->doc : "", mask,
                     spec->params ? spec->params : "", run, test, get});
    pending->back().plugin=plugin;
}

// Catch at the callback itself, including before applying trigger negation.
template<class F>
bool invoke_word(Word& word,F callback) noexcept {
    try {
        bool result=callback();
        word.failed=false;
        return result;
    } catch (...) {
        if (!word.failed) {
            word.failed=true;
            try {
                diagnostic((word.plugin+" word "+word.name+" threw a C++ exception during "+
                            (word.test?"trigger evaluation":"effect execution")).c_str());
            } catch (...) {} // Logging must not unwind through the engine either.
        }
        return false;
    }
}

bool run_effect(Word& word,mis_call& call) {
    return invoke_word(word,[&]{word.run(&call); return true;});
}

#ifdef MIS_LANGUAGE_SOURCE
// The provider accepts a plain function pointer and calls it synchronously.
void invoke_sync(Object* self,const Scope* scope,Word& word,mis_call& call) {
    static thread_local Word* active{};
    struct Restore { Word* previous; ~Restore(){active=previous;} } restore{active};
    active=&word;
    sources.invoke(self,scope,word.publisher,&call,[](mis_call* c){run_effect(*active,*c);});
}
#endif

void log_message(mis_call* call, const char* text) {
    if (!call || !text) return;
    struct Source { const char* file; int line; unsigned category; };
    const Source source{"mis", 0, 0x1000};
    engine.log(&source, "%s: %s", call->args.location.c_str(), text);
}

const char* argument(mis_call* call, const char* key) {
    if (!call || !key) return nullptr;
    const auto& values = call->args.values;
    auto it = values.find(key);
    return it == values.end() ? nullptr : it->second.c_str();
}

uint64_t supported(Object* self) { return instances.at(self).word->scopes; }

struct Chain {
    static inline thread_local Chain* top{};
    Chain* previous=top;
    Word* word;
    explicit Chain(Word* w):word(w){top=this;}
    ~Chain(){top=previous;}
    bool recursive() const {
        for(auto p=previous;p;p=p->previous)if(p->word==word){
            std::string path=word->name;
            for(auto q=previous;q;q=q->previous)path=q->word->name+" -> "+path;
            diagnostic(("Recursive word rejected: "+path).c_str());
            return true;
        }
        return false;
    }
};
struct Dispatch {
    Dispatch() { ++life::word_depth; }
    ~Dispatch() { --life::word_depth; }
};
#ifdef MIS_WORD_BORROW
script::Origin effect_origin(const Word& word) noexcept {
    return word.world_effect ? script::Origin::presentation : script::Origin::sync_effect;
}
#endif
template<class Invoke>
bool dispatch(Instance& item,const Scope* scope,Invoke invoke) {
#ifdef MIS_WORD_BORROW
    if(refs::source.resolve) {
        Dispatch guard;
        // Keep ordinary words on unrelated baseline scopes local. Never expose
        // the source's protected kind without a validated callback borrow.
        if(!refs::source.accepts(scope->kind)) {
            if(scope->kind!=2 && scope->kind!=4)return false;
            refs::Callback mask;
            script::LocalOnly local;
            auto id=scope->id;
            if(scope->kind==4 && item.word->test && refs::source.sites.country_trigger_id) {
                id=refs::source.sites.country_trigger_id(scope);
                if(id==UINT32_MAX)return false;
            }
            mis_call c{{static_cast<uint32_t>(scope->kind),id},item.args};
            return invoke(c);
        }
        auto world=life::current();
        if(!world || scope->id==UINT32_MAX)return false;
        if(item.word->world_effect && (scope->kind!=2 || item.word->page))return false;
        const auto origin=item.word->run ? effect_origin(*item.word) : script::Origin::sync_trigger;
        std::span<const std::string_view> keys{};
        auto route=refs::source.authorize(item.word->publisher,item.word->name,origin,keys);
        if(!route || life::current()!=world)return false;
        const auto raw=scope->id;
        auto obj=refs::source.resolve(scope,raw,world);
        if(!obj || life::current()!=world)return false;
        life::planet::Callback ticket(raw,obj,static_cast<uint32_t>(scope->kind));
        auto r=ticket.value();
        if(!r.kind)return false;
        mis_call c{r,item.args};
        refs::Context context{&c,{origin,route,world,r,reinterpret_cast<uintptr_t>(item.word->publisher)},scope,raw};
        refs::Enter enter(context);
        refs::Callback pin(c,r,item.word->scopes,keys);
        if(!refs::script_alive(r,world))return false;
        if(origin==script::Origin::presentation) {
            script::LocalOnly local;
            return invoke(c);
        }
        return invoke(c);
    }
#endif
    mis_call call{{static_cast<uint32_t>(scope->kind),scope->id},item.args};
    Dispatch guard;
    return invoke(call);
}
void execute(Object* self, const Scope* scope) {
    auto& item = instances.at(self);
    Chain path(item.word);
    if(path.recursive())return;
#if defined(MIS_WORD_BORROW) && defined(MIS_PLANET_START)
    if(!item.word->run || self->methods!=item.word->methods)return;
    refs::Site site(effect_origin(*item.word),self,scope,item.word->publisher,item.word->name);
#endif
    if (item.args.valid && item.positive && scope && (item.word->scopes & scope->kind)) {
#ifdef MIS_WITH_life
        if (item.word->world_effect && !life::current()) return;
        if (item.word->page && (!item.word->run || self->methods!=item.word->methods ||
            !page_fill::allows(item.word->publisher,item.word->name,self,scope,scope->kind,scope->id,item.args))) return;
#endif
#ifdef MIS_LANGUAGE_SOURCE
        if(item.word->sync){
            if(!script::domain(scope->kind) || scope->id==UINT32_MAX)return;
            if(refs::source.accepts(scope->kind)){
                dispatch(item,scope,[&](mis_call& c){
                    invoke_sync(self,scope,*item.word,c);
                    return true;
                });
                return;
            }
            Dispatch guard;
            mis_call call{{uint32_t(scope->kind),scope->id},item.args};
            invoke_sync(self,scope,*item.word,call);
            return;
        }
#endif
        dispatch(item,scope,[&](mis_call& c){return run_effect(*item.word,c);});
    }
}

bool evaluate(Object* self, const Scope* scope) {
    auto& item = instances.at(self);
    Chain path(item.word);
    if(path.recursive())return false;
#if defined(MIS_WORD_BORROW) && defined(MIS_PLANET_START)
    if(!item.word->test || self->methods!=item.word->methods)return false;
    refs::Site site(script::Origin::sync_trigger,self,scope,item.word->publisher,item.word->name);
#endif
    if (!item.args.valid || !scope || !(item.word->scopes & scope->kind)) return false;
    return dispatch(item,scope,[&](mis_call& c){
        return invoke_word(*item.word,[&]{return (item.word->test(&c)!=0)==item.positive;});
    });
}

#include "ordered.inc"

bool validate_block(Object* self) {
    return instances.at(self).args.valid;
}
using Destroy = void* (*)(Object*, unsigned);
void* destroy(Object* self, unsigned flags) {
    auto& item = instances.at(self);
    auto original = item.word->run ? engine.effect_table : engine.trigger_table;
#if defined(MIS_WORD_BORROW) && defined(MIS_PLANET_START)
    if(refs::source.sites)refs::source.sites.destroyed(self);
#endif
#ifdef MIS_LANGUAGE_SOURCE
    sources.forget(self);
#endif
    instances.erase(self);
    self->methods = original;
    return reinterpret_cast<Destroy>(original[0])(self, flags);
}

bool read(Object* self, void* reader, uint64_t scopes) {
    auto& item = instances.at(self);
    item.args={};
    String where{};
    engine.location(reader, &where);
    item.args.location.assign(where.data(), where.length);
    engine.string_drop(&where);
    if (item.word->params.empty()) {
        using Read = bool (*)(Object*, void*, uint64_t);
        if (item.word->run) {
            auto ok = reinterpret_cast<Read>(engine.effect_table[1])(self, reader, scopes);
            item.positive = reinterpret_cast<unsigned char*>(self)[engine.effect_flag] != 0;
            return ok;
        }
        auto ok = reinterpret_cast<Read>(engine.trigger_table[5])(self, reader, scopes);
        item.positive = reinterpret_cast<bool (*)(Object*)>(engine.trigger_table[3])(self);
        return ok;
    }
    if (item.word->run) {
        // Opt in to a scalar alias for a required string field.
        const auto& spec=item.word->params;
        auto v=engine.reader_value;
        if (spec.ends_with(":scalar") && spec.find(' ')==spec.npos &&
            field_at<uint32_t>(reader,v-16)!=3) {
            auto value=field_at<const char*>(reader,v);
            if (!value) return false;
            auto& p=item.args.items.emplace_back();
            p.named=true;
            p.key=spec.substr(0,spec.size()-7);
            p.value=value;
            p.location=item.args.location;
            item.args.values[p.key]=p.value;
        } else engine.read_block(self, reader, scopes);
    } else {
        // The block reader needs a real effect, including its source location.
        // Borrow one just for parsing and move the captured pairs to the trigger.
        auto temp = static_cast<Object*>(engine.effect_create(nullptr));
        Slot methods[30];
        std::copy_n(engine.effect_table, 30, methods);
        methods[2] = reinterpret_cast<Slot>(pair);
        temp->methods = methods;
        auto& parsed = instances[temp];
        engine.read_block(temp, reader, scopes);
        parsed.args.location=std::move(item.args.location);
        item.args=std::move(parsed.args);
        instances.erase(temp);
        temp->methods = engine.effect_table;
        reinterpret_cast<Destroy>(temp->methods[0])(temp, 1);
    }
    if (!item.args.valid) {
        mis_call call{{},item.args};
        log_message(&call,"invalid parameter block");
        return false;
    }
    {
        item.args.valid=param::ordered(item.word->name,item.word->params,item.args.items,item.args.location,
          [&](const std::string& location,const std::string& reason) {
            Arguments where{}; where.location=location;
            mis_call c{{},where};
            log_message(&c,reason.c_str());
          });
    }
#ifdef MIS_LANGUAGE_SOURCE
    if(item.args.valid && item.word->plan) {
        const language::RegisteredWord word{item.word,item.word->plugin,item.word->name};
        item.args.location=word.label()+" at "+item.args.location;
        mis_call loading{{},item.args};
        if(!sources.record(self,word,&loading,item.word->plan,item.word->scopes,scopes)) {
            item.args.valid=false;
            mis_call call{{},item.args};
            log_message(&call,(item.word->name + ": invalid synchronous block").c_str());
        }
    }
#endif
    // A complete block has been consumed. An invalid trigger must remain false,
    // not vanish from the surrounding condition as an unread token.
    return true;
}

Object* create(Factory* factory) {
    for (auto& word : words) {
        if (factory->methods != word.factory) continue;
        auto make = word.run ? engine.effect_create : engine.trigger_create;
        auto object = static_cast<Object*>(make(factory));
        instances.insert_or_assign(object, Instance{&word, {}});
        object->methods = word.methods;
        return object;
    }
    return nullptr;
}
} // namespace

#ifdef MIS_LANGUAGE_SOURCE
bool language::registered(const void* node,life::Entry pub,uint64_t kind) noexcept {
    auto i=instances.find(static_cast<Object*>(const_cast<void*>(node)));
    if(i==instances.end())return false;
    const auto* w=i->second.word;
    return w && w->sync && w->publisher==pub && script::domain(kind) && (w->scopes & kind);
}
#endif
text_source::Publisher text::publisher(std::string_view key,uint64_t registration) noexcept {
    if(!collecting && registration && !services::closed())
        for(const auto& w:words)
            if(w.get && w.registration==registration && w.name==key) return w.publisher;
    return nullptr;
}

const mis_host* host() {
    static const mis_host api = [] {
#ifdef MIS_WITH_life
        page_fill::freeze();
#endif
#ifdef MIS_WORD_BORROW
        refs::frozen=true;
#endif
        mis_host h{};
        h.abi = MIS_ABI;
        h.effect = [](const mis_word* word, Run run) { add(word, run, nullptr); };
        h.trigger = [](const mis_word* word, Test test) { add(word, nullptr, test); };
        h.scope = [](mis_call* call) {
#ifdef MIS_WORD_BORROW
            if(refs::source.resolve && call && refs::source.accepts(call->ref.kind) &&
               !refs::checked(*call,call->ref))return mis_ref{};
#endif
            return call ? call->ref : mis_ref{};
        };
        h.arg = argument;
        h.log = log_message;
#ifdef MIS_WITH_text
        text::registry([](const mis_word* w,Getter get){ add(w,nullptr,nullptr,get); },
            [](std::string_view name,mis_ref ref)->const char* {
#ifdef MIS_WORD_BORROW
                // Presentation has no synchronous planet grant. Keep native text.
                if(refs::source.resolve && (ref.kind==2 || life::word_depth))return nullptr;
#endif
                if(collecting || (ref.kind!=2 && ref.kind!=4) || ref.id==UINT32_MAX) return nullptr;
                for(const auto& w:words) if(w.get && w.name==name && (w.scopes & ref.kind)){
                    Arguments args{};
                    mis_call call{ref,args};
                    return w.get(&call);
                }
                return nullptr;
            });
#endif
        services::connect(h);
        return h;
    }();
    return &api;
}

bool has_words() {
    collecting = false;
    return std::any_of(words.begin(),words.end(),[](const Word& w){return !w.get;});
}

#include "admit.inc"

void register_words() {
    if (!*engine.effect_db || !*engine.trigger_db) return diagnostic("script database unavailable");
    for (auto& word : words) {
        if(word.get) continue;
        String name{};
        engine.string_init(&name, word.name.c_str());
        auto id = engine.token(&name, false);
        engine.string_drop(&name);
        if (!id) continue;
        word.factory[0] = engine.factory_drop;
        word.factory[1] = reinterpret_cast<Slot>(create);
        auto factory = new (engine.allocate(sizeof(Factory))) Factory{word.factory, word.doc.c_str()};
        auto& slots = word.methods;
        std::copy_n(word.run ? engine.effect_table : engine.trigger_table, 30, slots);
        slots[0] = reinterpret_cast<Slot>(destroy);
        if (word.run) {
            slots[1] = reinterpret_cast<Slot>(read);
            slots[2] = reinterpret_cast<Slot>(pair);
            slots[11] = reinterpret_cast<Slot>(execute);
            slots[17] = reinterpret_cast<Slot>(supported);
            engine.effect_register(*engine.effect_db, id, factory);
        } else {
            slots[3] = reinterpret_cast<Slot>(evaluate);
            slots[5] = reinterpret_cast<Slot>(read);
            if (!word.params.empty()) slots[12] = reinterpret_cast<Slot>(validate_block);
            engine.trigger_register(*engine.trigger_db, id, factory);
        }
        diagnostic(word.name.c_str());
    }
}
}
