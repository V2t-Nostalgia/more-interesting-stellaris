// Private single owner, world-only. Included by startup.cpp after verification code.
namespace mis::planet_start {
namespace {
thread_local Sources inputs{};
thread_local life::Edge enter{};
thread_local bool admitted{};
bool begin(uint64_t id) noexcept {
    if(!admitted || !id || life::word_depth || life::retiring() || life::current() ||
       !refs::begin_world(id))return false;
    if(enter(id))return true;
    refs::revoke();
    return false;
}
bool attach(life::Edge up,life::Edge down,life::Frame tick) noexcept {
    if(tick || !up || !down)return false;
    enter=up;

    return inputs.install(begin,down,nullptr);
}
void detach() noexcept {
    admitted=false;
    inputs.remove();
    inputs={};
}
bool withdraw(uint64_t) noexcept {
    refs::revoke();
    return true;
}
bool prepare() noexcept {
    inputs=verified_sources();
    auto& w=inputs.words;
    if(!w.authorize || !w.resolve || !w.number || !inputs.install || !inputs.remove ||
       !life::connect(attach,nullptr,detach,withdraw)){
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
