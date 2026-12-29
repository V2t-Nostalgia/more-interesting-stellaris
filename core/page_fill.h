// SPDX-License-Identifier: MIT
#pragma once
#include "life/bind.h"
#include <thread>
#include <string_view>
struct Arguments;
namespace mis::page_fill {
// Private proof for one receiver occurrence. Only the trusted host can supply this proof.
// Receiver addresses alone cannot distinguish reuse. Epoch and occurrence never recycle.
struct Proof {
    uint64_t world{}, occurrence{}, registration{};
    const void *event{}, *receiver{}, *body{}, *picture{};
    bool operator==(const Proof&) const = default;
};
// Before projection only. Arguments and opaque objects expire with this call.
// The private host installs one synchronous source before composing the table.
using Permit=bool (*)(life::Entry,std::string_view,const void*,const void*,uint64_t,uint32_t,const Arguments&) noexcept;
namespace detail {
inline Permit source{};
inline bool sealed{};
inline thread_local bool checking{};
inline std::thread::id thread;
}
inline bool prepare(Permit p) noexcept {
    if (!p || detail::sealed || detail::source) return false;
    detail::thread=std::this_thread::get_id();
    detail::source=p;
    return true;
}
inline void freeze() noexcept { detail::sealed=true; }
inline bool allows(life::Entry entry,std::string_view name,const void* node,const void* scope,
                   uint64_t kind,uint32_t id,const Arguments& args) noexcept {
    if (!detail::sealed || !detail::source || detail::checking || life::word_depth ||
        detail::thread!=std::this_thread::get_id() || !entry || !node || !scope) return false;
    auto world=life::current();
    if (!world) return false;
    detail::checking=true;
    bool ok=detail::source(entry,name,node,scope,kind,id,args);
    detail::checking=false;
    return ok && life::current()==world;
}
using Inspect=bool (*)(Proof&) noexcept;
class Binding {
    std::thread::id owner=std::this_thread::get_id();
    Inspect inspect;
    Proof bound{};
    uint64_t last{}, revision{};
    bool busy{}, closing{};
    bool same() const noexcept {
        Proof now{};
        return inspect && bound.world && life::current()==bound.world &&
               inspect(now) && now==bound && life::current()==bound.world;
    }
public:
    explicit Binding(Inspect source) noexcept:inspect(source){}
    Binding(const Binding&)=delete;
    Binding& operator=(const Binding&)=delete;
    bool open() noexcept {
        if(owner!=std::this_thread::get_id() || busy || closing || bound.world || !inspect)return false;
        Proof p{};
        if(!inspect(p) || !p.world || life::current()!=p.world || p.occurrence<=last ||
           !p.registration || !p.event || !p.receiver || !p.body || !p.picture || p.body==p.picture)return false;
        bound=p;last=p.occurrence;revision=0;return true;
    }
    bool matches(const Proof& p) const noexcept {return bound==p && p.world && p.world==life::current();}
    uint64_t receipt() const noexcept {return owns()?bound.registration:0;}
    bool owns() const noexcept {
        return owner==std::this_thread::get_id() && !closing && same();
    }
    // Owner-only, actual pre-fill notification. Never called by a getter, polling
    // timer or worker. Caller must still validate destination before assignment.
    bool before_fill(uint64_t serial,life::Frame pulse) noexcept {
        if(!pulse || !owns() || busy || serial<=revision)return false;
        revision=serial;busy=true;
        bool ok=pulse(bound.world,serial);
        busy=false;
        return ok && owns();
    }
    // Revoke before reuse. Failed restoration retains the binding for outer retry.
    bool withdraw(bool (*restore)() noexcept) noexcept {
        if(owner!=std::this_thread::get_id() || !restore || busy || !same())return false;
        closing=true;busy=true;
        bool ok=restore();
        busy=false;
        if(!ok)return false;
        bound={};closing=false;return true;
    }
};
}
