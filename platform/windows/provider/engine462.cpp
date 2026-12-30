// SPDX-License-Identifier: MPL-2.0
#include "bridge.h"

namespace mis::picture462::engine {
using ordinary462::detail::at;
using ordinary462::detail::add;
using ordinary462::detail::Key;
static uintptr_t image() noexcept {return reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));}
namespace {
using Context=void*(*)();
using Create=void*(*)(void*,const unsigned*,const void*,unsigned,const char*);
using Upload=void(*)(void*,const void*,unsigned,unsigned,unsigned,void*);
using Release=void(*)(void*);
template<class T> T slot(size_t offset) noexcept {
    return at<T>(reinterpret_cast<Ptr>(image()),offset);
}
bool backend() noexcept {
    auto base=reinterpret_cast<Ptr>(image());
    return base && base==GetModuleHandleW(nullptr) &&
        slot<Ptr>(0x2a42970)==add(base,0x1eb5510) &&
        slot<Ptr>(0x2a42b68)==add(base,0x1eb8860) &&
        slot<Ptr>(0x2a42b18)==add(base,0x1eb91e0) &&
        slot<Ptr>(0x2a42b50)==add(base,0x1eb9820) &&
        slot<Ptr>(0x2a42b00)==add(base,0x1eb98d0);
}

template<class Visit>
bool icons(Ptr c,Visit& visit) {
    const int count=at<int>(c,0x6bc),children=at<int>(c,0x884);
    auto names=at(c,0x6b0),items=at(c,0x698),sub=at(c,0x878);
    if(count<0 || count!=at<int>(c,0x6a4) || (count && (!names || !items)) ||
       children<0 || (children && !sub))return false;
    for(int i=0;i<count;++i){
        auto icon=at(items,8ull*i);
        if(!icon || !visit(icon,add(names,sizeof(Key)*i)))return false;
    }
    for(int i=0;i<children;++i){
        auto child=at(sub,8ull*i);
        if(!child || !icons(child,visit))return false;
    }
    return true;
}

bool exclusive(const Native& n) noexcept {
    auto base=reinterpret_cast<Ptr>(image());
    auto windows=at(n.idler,0x170);
    int count=at<int>(n.idler,0x17c);
    if(!windows || count<=0 || count>4096)return false;
    using Named=Ptr(*)(const Key*,Ptr,Ptr);
    Key name("event_picture");
    for(int i=0;i<count;++i){
        auto w=at(windows,8ull*i);
        if(!w)return false;
        bool custom=at(w)==add(base,0x2635110);
        if(w==n.window || (!custom && at(w)!=add(base,0x25fb380)))continue;
        auto c=at(w,0x78);
        if(!c || c==n.container || at(c)!=add(base,0x2789d50))return false;
        auto distinct=[&](Ptr icon,Ptr){
            if(icon==n.icon || at(icon)!=add(base,0x278ba08))return false;
            auto sprite=at(icon,0x188);
            if(sprite==n.sprite)return false;

            if(!sprite || at(sprite)!=add(base,0x278ff90))return custom;
            return at(sprite,0x38)!=n.type && at(sprite,0x160)!=n.type;
        };
        if(custom){
            if(!icons(c,distinct))return false;
        }else{
            auto icon=reinterpret_cast<Named>(image()+0x1de3170)(&name,add(c,0x6a8),add(c,0x690));
            if(!icon || !distinct(icon,nullptr))return false;
        }
    }
    return true;
}
}
bool inspect(Identity& id,Picture& p,bool publishing) noexcept {
    if(!backend() || !acquire(id,p,publishing))return false;
    id.index=at<int>(id.n.type,0x1f0);
    id.context=slot<Context>(0x2a42970)();
    return id.world && id.receipt && id.context && (!publishing || exclusive(id.n));
}
void* create(void* ctx,unsigned w,unsigned h) noexcept {
    const unsigned desc[]{w,h,1,13,0,0,3};
    return slot<Create>(0x2a42b68)(ctx,desc,nullptr,0,"MIS event picture");
}
void upload(void* ctx,const unsigned char* pixels,unsigned w,unsigned h,void* obj) noexcept {
    slot<Upload>(0x2a42b18)(ctx,pixels,w,h,4,obj);
}
void release(void* obj) noexcept {slot<Release>(0x2a42b50)(obj);}
bool swap(const Identity& id,Ptr expected,Ptr desired) noexcept {
    if(!backend() || !expected || !desired ||
       slot<Context>(0x2a42970)()!=id.context || at<int>(id.n.type,0x1f0)!=id.index)return false;
    Identity fresh{}; Picture p{};
    if(!inspect(fresh,p,false) || fresh!=id || p.texture!=expected)return false;
    auto field=reinterpret_cast<void* volatile*>(const_cast<void*>(add(id.n.type,0x1b0)));
    return InterlockedCompareExchangePointer(field,const_cast<void*>(desired),
                                             const_cast<void*>(expected))==expected;
}
}
