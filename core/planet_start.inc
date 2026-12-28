// SPDX-License-Identifier: MPL-2.0
// Single owner, optional frames on the same subscription. Included by startup.cpp after verification code.
#ifdef MIS_JOINT_VIEWS
#include "joint.inc"
#endif
namespace mis::planet_start {
namespace {
thread_local Sources inputs{};
thread_local life::Edge enter{};
thread_local bool admitted{};
bool begin(uint64_t id) noexcept {
    if(!admitted || !id || life::word_depth || life::retiring() || life::current() ||
       !refs::begin_world(id))return false;
#ifdef MIS_JOINT_VIEWS
    if(!text::begin(id)){refs::revoke();return false;}
    if(!pair.arm(id,end_text,end_media)){refs::revoke();text::end();return false;}
    objects_live=true;
    if(enter(id))return true;
    withdraw(id); // no callbacks ran, fail closed if cleanup is pending
    return false;
#else
    if(enter(id))return true;
    refs::revoke();
    return false;
#endif
}
bool attach(life::Edge up,life::Edge down,life::Frame tick) noexcept {
    if(bool(tick)!=inputs.frames || !up || !down)return false;
    enter=up;

    return inputs.install(begin,down,tick);
}
void detach() noexcept {
    admitted=false;
    inputs.remove();
    inputs={};
}
#ifndef MIS_JOINT_VIEWS
bool withdraw(uint64_t) noexcept {
    refs::revoke();
    return true;
}
#endif
bool prepare() noexcept {
    #ifdef MIS_INSTALLED
    inputs=sources.script();
#else
    inputs=verified_sources();
#endif
    auto& w=inputs.words;
    if(!w.sites || !w.authorize || !w.resolve || (w.kind==2 && !w.number) || !inputs.install || !inputs.remove ||
       !life::connect(inputs.frames ? nullptr : attach, inputs.frames ? attach : nullptr, detach, withdraw)){
        inputs={};
        diagnostic("planet source unavailable");
        return false;
    }
    if(!refs::prepare_words(w)){
        life::shutdown(); // before host(), registration or any world
        diagnostic("planet source frozen or occupied");
        return false;
    }
    diagnostic("planet source registered; world pending");
    return true;
}
}
}
