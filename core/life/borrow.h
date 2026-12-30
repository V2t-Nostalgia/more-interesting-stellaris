// SPDX-License-Identifier: MIT
#pragma once
#include "planet.h"
#include "bind.h"
namespace mis::life::planet {
// Single owner. The caller re-resolves the engine object on every use.
inline lease::Planet issuer;
inline bool held{};
inline mis_ref acquire(uint32_t raw,const void* resolved,uint32_t kind=2) noexcept {
    if (!current() || held) return {};
    auto r=issuer.borrow(current(),raw,resolved,kind);
    held=r.kind!=0;
    return r;
}
inline bool valid(mis_ref r,uint32_t raw,const void* resolved) noexcept {
    return current() && issuer.matches(r,current(),raw,resolved);
}
class Callback final {
    lease::Planet::Borrow previous_=issuer.suspend();
    mis_ref value_;
public:
    Callback(uint32_t raw,const void* obj,uint32_t kind=2) noexcept{held=false;value_=acquire(raw,obj,kind);}
    Callback(const Callback&)=delete;
    Callback& operator=(const Callback&)=delete;
    ~Callback(){issuer.restore(previous_);held=previous_.object!=nullptr;}
    mis_ref value() const noexcept{return value_;}
};
}
