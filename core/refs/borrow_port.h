// SPDX-License-Identifier: MPL-2.0
#pragma once
#include "dynamic.h"
#include "bind.h"
#include "../call.h"
#include "../script/provider.h"
#include <string>

namespace mis::dynamic {
// Host-owned route. Runtime supplies current authorization and enters a new
// refs::Callback on native scope transitions. Never export Runtime to plugins.
template<class Runtime>
class BorrowPort final {
    Runtime& rt;
    const script::Frame start;
    bool allowed() const noexcept {
        const auto f=rt.authority();
        return start.route && start.world && f.route==start.route &&
               f.world==start.world && f.origin==start.origin &&
               (f.origin==script::Origin::sync_effect || f.origin==script::Origin::sync_trigger);
    }
public:
    explicit BorrowPort(Runtime& r) noexcept : rt(r),start(r.authority()) {}
    BorrowPort(const BorrowPort&)=delete;
    BorrowPort& operator=(const BorrowPort&)=delete;
    bool active() const noexcept {return allowed() && rt.active();}
    bool live(mis_call& c) const noexcept {
        return active() && rt.owns(c) && refs::script_alive(c.ref,start.world);
    }
    mis_ref ref(mis_call& c) const noexcept {return live(c)?c.ref:mis_ref{};}
    std::optional<double> lookup(mis_call& c,Text name) const {
        if (!live(c) || name.find('\0')!=Text::npos) return {};
        const std::string key(name);
        return refs::lookup(c.ref,key.c_str());
    }
    template<class F> bool enter(Expression e,F visit) {
        if(!active())return false;
        // Effect-backed event target selectors cannot run in a trigger.
        if(e.kind==Kind::target && start.origin!=script::Origin::sync_effect)return false;
        if(e.kind!=Kind::target && e.kind!=Kind::current)return false;
        return rt.enter(e,visit);
    }
};

// Only for an admitted declaration during loading. Never splice runtime data.
// The inner word is a private synchronous sink, inert outside its selector.
inline std::optional<std::string> selector_source(Text declared) {
    if(parse(declared).kind!=Kind::target)return {};
    const std::string t(declared);
    return "if = { limit = { exists = "+t+" } "+t+" = { mis_sample_enter = yes } }";
}
}
