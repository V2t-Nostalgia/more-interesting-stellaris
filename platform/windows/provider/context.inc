// SPDX-License-Identifier: MPL-2.0
// Same provider translation unit, after site.inc and sync.inc.
extern "C" __declspec(dllexport) void* mis_private_live(uint64_t* serial_out, uint64_t* epoch_out) noexcept {
 if(!serial_out||!epoch_out||!valid()||mis::life::current()!=generation||mis::life::retiring()||mis::services::closed())return nullptr;
 *serial_out=generation;*epoch_out=epoch;
 return g_game.get();
}
extern "C" __declspec(dllexport) const wchar_t* mis_private_user() noexcept {
 return catalog::active?catalog::user.c_str():nullptr;
}
extern "C" __declspec(dllexport) bool mis_private_subject(mis_ref ticket,const char* label,bool test,uint32_t* out) noexcept{
 using namespace mis::planet_start;
 if(!out||!label||!valid()||!subject||!ordinary||!issued||depth!=1||!node||
    word!=label||site_origin!=(test?O::sync_trigger:O::sync_effect)||
    ticket.kind!=subject->kind||mis::refs::word_frame().route!=node||
    !mis::refs::script_alive(ticket,generation))return false;
 *out=subject->id;return true;
}
