// SPDX-License-Identifier: MPL-2.0
#include "services.h"
#include "words.h"
#ifdef MIS_INSTALLED
#include "installed.inc"
#else
#include "groups.inc"
#endif
#include <atomic>
#include <type_traits>

namespace mis::services {
namespace {
bool equal(const mis_host& a,const mis_host& b) {
#define SAME(slot) a.slot==b.slot
    return SAME(abi) && SAME(effect) && SAME(trigger) && SAME(scope) && SAME(arg) &&
           SAME(log) && SAME(each_frame) && SAME(on_world) && SAME(text) && SAME(write) &&
           SAME(present) && SAME(close_surface) && SAME(compile) && SAME(test) &&
           SAME(run) && SAME(fire) && SAME(alive) && SAME(var) && SAME(read_file) && SAME(list);
#undef SAME
}
template<class... Field>
void apply(mis_host& h,Binder bind,const char* error,Field... fields) {
    if (!bind) return;
    auto proposed=h;
    try { bind(proposed); }
    catch (...) { diagnostic(error); return; }
    auto owned=h;
    ((owned.*fields=proposed.*fields),...);
    if (!equal(owned,proposed) || (owned.present && !owned.close_surface)) {
        diagnostic(error);
        return;
    }
    h=owned;
}
}
void compose(mis_host& h,const Groups& g) {
    // Each module decides readiness from its own provider and prior bindings.
    apply(h,g.life,"life bind rejected",&mis_host::each_frame,&mis_host::on_world);
    apply(h,g.files,"files bind rejected",&mis_host::read_file,&mis_host::list);
    apply(h,g.refs,"refs bind rejected",&mis_host::alive,&mis_host::var);
    apply(h,g.script,"script bind rejected",&mis_host::compile,&mis_host::test,&mis_host::run,&mis_host::fire);
    apply(h,g.text,"text bind rejected",&mis_host::text,&mis_host::write);
    apply(h,g.media,"media bind rejected",&mis_host::present,&mis_host::close_surface);
}
namespace {
// One immutable published table. Copies made by plugins must also stop working.
// Internal teardown calls use their own providers, never the published table.
std::atomic<bool> aborted{false};
template<auto Field, class R, class... Args>
void guard(R (*&slot)(Args...)) {
    if (!slot) return;
    static const auto target=slot;
    slot=[](Args... args)->R {
        if (!closed()) return target(args...);
        if constexpr (!std::is_void_v<R>) return {};
    };
}
}
bool closed() noexcept { return aborted.load(); }
void close_admission() noexcept { aborted.store(true); }
void connect(mis_host& h) {
    compose(h,selected());
#define GUARD(k) guard<&mis_host::k>(h.k)
    GUARD(effect); GUARD(trigger); GUARD(scope); GUARD(arg); GUARD(log);
    GUARD(each_frame); GUARD(on_world); GUARD(read_file); GUARD(list);
    GUARD(alive); GUARD(var); GUARD(compile); GUARD(test); GUARD(run); GUARD(fire);
    GUARD(text); GUARD(write); GUARD(present); GUARD(close_surface);
#undef GUARD
}
}
