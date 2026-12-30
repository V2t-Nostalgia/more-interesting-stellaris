// SPDX-License-Identifier: MIT
#pragma once
#include <mis/mis.h>
namespace mis::lease {
// One issuer per process/dispatch thread. Never reuse a public id.
// Never publish an engine id from another API in this namespace.
class Planet {
    uint64_t last_{};
    uint32_t issued_{}, ticket_{}, raw_{}, kind_{};
    const void* object_{};
    bool active_{}, borrowed_{};
public:
    Planet()=default;
    Planet(const Planet&)=delete;
    Planet& operator=(const Planet&)=delete;
    bool begin(uint64_t serial) noexcept {
        if(active_ || borrowed_ || serial<=last_)return false;
        last_=serial;
        active_=true;
        return true;
    }
    void revoke() noexcept {active_=false;}
    // The borrowed id expires when this callback returns, even within the same event.
    mis_ref borrow(uint64_t serial,uint32_t raw,const void* object,uint32_t kind=2) noexcept {
        if((kind!=2 && kind!=64 && kind!=8) || !active_ || serial!=last_ || borrowed_ || !object ||
           raw==UINT32_MAX || issued_>=UINT32_MAX-1)return {};
        raw_=raw;
        object_=object;
        borrowed_=true;
        kind_=kind;
        ticket_=++issued_;
        return {kind_,ticket_};
    }
    bool matches(mis_ref r,uint64_t serial,uint32_t live,const void* object) const noexcept {
        return borrowed_ && active_ && serial==last_ && r.kind==kind_ && r.id==ticket_
            && live==raw_ && object==object_;
    }
    struct Borrow { uint32_t ticket,raw,kind; const void* object; };
    Borrow suspend() noexcept {
        Borrow saved{ticket_,raw_,kind_,object_};
        release();
        return saved;
    }
    void restore(Borrow b) noexcept {
        ticket_=b.ticket;raw_=b.raw;kind_=b.kind;object_=b.object;
        borrowed_=object_!=nullptr;
    }
    void release() noexcept {borrowed_=false; object_=nullptr;}
};
}
