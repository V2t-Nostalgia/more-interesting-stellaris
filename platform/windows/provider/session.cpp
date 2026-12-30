// SPDX-License-Identifier: MPL-2.0
#include "session.h"
#include "words.h"
#include "iag_native_runtime/game_api.h"
#include <windows.h>
namespace session {
using namespace iag::native_runtime;
static std::unique_ptr<GameApi> game;
static void* idler{};
static uint64_t serial{};
static unsigned char mode=255;
static int lobby=-1;
bool install(uintptr_t base){
    const auto& p=ActiveStellarisProfile();
    auto dos=reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    auto nt=reinterpret_cast<const IMAGE_NT_HEADERS64*>(base+dos->e_lfanew);
    if(nt->FileHeader.TimeDateStamp!=p.core.pe_timestamp||nt->OptionalHeader.SizeOfImage!=p.core.image_size)return false;
    auto candidate=std::make_unique<GameApi>(base,p);
    if(!candidate->VerifySessionAnchors())return false;
    game=std::move(candidate);
    return true;
}
// Desktop 4.6.2. Read the native idler, never write its mode or lobby state.
static bool observe(void* self) noexcept{
    if(!game||!self)return false;
    const auto& p=game->profile().producer_queries;
    if(game->GlobalPointer(p.current_in_game_idler)!=self)return false;
    MemoryReader reader;
    uintptr_t table{};
    unsigned char value{};
    int room{};
    if(!reader.Read(self,0,table)||table!=game->Address(p.in_game_idler_vtable)||
       !reader.Read(self,0x180,value)||value>1||
       !reader.Read(reinterpret_cast<void*>(game->Address(0x3399d98)),0,room))return false;
    lobby=room;
    return idler==self&&mode==value;
}
static void activate(void* self) noexcept{
    ++serial;
    idler=self;
    mode=255;
    MemoryReader reader;
    if(self&&!reader.Read(self,0x180,mode))idler=nullptr;
}
bool local_audience(const void* country) noexcept{
    return country&&active()&&game->LocalObservedCountry()==country;
}
bool matches(uint64_t epoch,const void* world) noexcept{
    return epoch==serial && world && active() && game->CurrentGameState()==world;
}
bool active() noexcept{return serial&&observe(idler)&&game->CurrentGameState();}
}
