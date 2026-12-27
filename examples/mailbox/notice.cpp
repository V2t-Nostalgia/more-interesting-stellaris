// SPDX-License-Identifier: MIT
#define MIS_BUILD_PLUGIN
#include <mis/mis.h>
#include "wire.hpp"
#include <bcrypt.h>
#pragma comment(lib,"bcrypt.lib")

namespace {
using namespace mail;
mis_host api{};
DWORD owner{};
uint64_t ticket{};
bool world{},page{};
std::string channel,sprite;
std::shared_ptr<Job> current;
void* surface{};
ULONGLONG deadline{};

void declaration(const void* bytes,size_t size,void*) {
    if(!bytes || !size || size>160)return;
    std::string_view text(static_cast<const char*>(bytes),size);
    auto take=[&](std::string_view key){
        if(!text.starts_with(key))return std::string_view{};
        text.remove_prefix(key.size());
        auto e=text.find('\n');
        auto value=text.substr(0,e);
        text.remove_prefix(e==text.npos?text.size():e+1);
        if(value.ends_with('\r'))value.remove_suffix(1);
        return value;
    };
    auto a=take("channel="), b=take("picture=");
    if(!text.empty() || a.empty() || a.size()>48 || b.size()<5 || b.size()>63 ||
       !b.starts_with("GFX_") ||
       a.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789_-")!=a.npos ||
       b.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_")!=b.npos)return;
    channel.assign(a);sprite.assign(b);
}
void clear() noexcept {
    page=false;
    if(current)current->cancel.store(true);
    if(surface){api.close_surface(surface);surface=nullptr;}
    if(current) MAIL_TRACE("release",ticket);
    current.reset();
}
void enter() noexcept {clear();world=true;MAIL_TRACE("enter",ticket);}
void leave() noexcept {clear();world=false;MAIL_TRACE("leave",ticket);}
const char* body(mis_call* c) noexcept {
    if(GetCurrentThreadId()!=owner || !world || !page || !surface || !current ||
       current->ticket!=ticket || !c || api.scope(c).kind!=4)return nullptr;
    return current->result.body.c_str();
}
void pulse(void*) noexcept {
    if(GetCurrentThreadId()!=owner || !world || !page || !current || surface)return;
    auto& j=*current;
    if(j.ticket!=ticket || j.cancel.load())return;
    if(GetTickCount64()>=deadline){j.cancel.store(true);return;}
    unsigned state=1;
    if(!j.state.compare_exchange_strong(state,2))return;
    if(!j.ok || !api.present(sprite.c_str(),j.result.width,j.result.height,j.result.pixels.data(),&surface) || !surface){
        j.cancel.store(true);MAIL_TRACE("rejected",ticket);return;
    }
    MAIL_OBSERVE(j);
}
// A script callback can never create authority or start an exchange.
void hint(mis_call*) noexcept {}
}

// Synchronous companion callbacks from the verified, single-receiver page source.
// The page source retains the module until every outstanding worker exits.
extern "C" __declspec(dllexport) bool notice_begin() noexcept {
    if(GetCurrentThreadId()!=owner || !world || page || current || ticket==UINT64_MAX)return false;
    page=true;
    try {
        unsigned char random[16];
        if(BCryptGenRandom(nullptr,random,sizeof random,BCRYPT_USE_SYSTEM_PREFERRED_RNG))return true;
        auto j=std::make_shared<Job>();
        for(auto b:random){
            constexpr char alphabet[]="0123456789abcdef";
            j->request.push_back(alphabet[b>>4]);j->request.push_back(alphabet[b&15]);
        }
        j->channel=channel;j->ticket=++ticket;
        deadline=GetTickCount64()+8000;
        auto arg=new std::shared_ptr<Job>(j);
        current=j;
        MAIL_TRACE("open",ticket);
        auto th=reinterpret_cast<HANDLE>(_beginthreadex(nullptr,0,worker,arg,0,nullptr));
        if(!th){delete arg;current.reset();return true;}
        CloseHandle(th);
    } catch(...){current.reset();}
    return true; // Empty fallback remains valid when submission fails.
}
extern "C" __declspec(dllexport) bool notice_retire() noexcept {
    if(GetCurrentThreadId()!=owner || !world || !page)return false;
    clear();MAIL_TRACE("closed",ticket);return true;
}
extern "C" void mis_plugin(const mis_host* h){
    if(!h || h->abi!=MIS_ABI || owner || !h->read_file || !h->scope || !h->effect ||
       !h->text || !h->on_world || !h->each_frame || !h->present || !h->close_surface)return;
    if(!h->read_file("mis/mailbox.txt",declaration,nullptr) || channel.empty() || sprite.empty())return;
    if(!MAIL_INIT())return;
    api=*h;owner=GetCurrentThreadId();
    static constexpr mis_word effect{"mis28_local_notice","country","point:string","Passive script marker."};
    static constexpr mis_word text{"m23_desc","country","","Current authorized letter."};
    h->on_world(enter,leave);
    h->each_frame(pulse,nullptr);
    h->effect(&effect,hint);h->text(&text,body);
    MAIL_TRACE("init",0);
}
