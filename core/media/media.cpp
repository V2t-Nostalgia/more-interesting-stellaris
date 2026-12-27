// SPDX-License-Identifier: MPL-2.0
#include "bind.h"
#include "provider.h"
#include "../life/bind.h"
#include <mis/engine_adapter.h>
#include <new>
#include <list>
#include <string>
#include <string_view>
#include <atomic>
#if !defined(_M_X64) || defined(_M_ARM64EC)
#error This cookie representation requires Windows x64
#endif
namespace mis::media {
namespace {
Provider ops{};
std::atomic<DWORD> owner{};
bool busy{}, fault{}, sealed{};
uintptr_t issued{};
struct Image;
struct Slot {
    std::string key;
    void* cookie{};
    mis_surface* surface{};
    Image* attached{};
};
std::list<Slot> live;
Slot* staging{};
bool here(){return owner.load()==GetCurrentThreadId();}
struct Guard {Guard(){busy=true;} ~Guard(){busy=false;}};
struct Image {
    Slot* slot{};
    Target grant;
    ComPtr<View> view;
};
mis_status create(void*,uint32_t,uint32_t,mis_engine_texture** out){
    auto img=new(std::nothrow) Image{};
    *out=reinterpret_cast<mis_engine_texture*>(img);
    return img ? MIS_STATUS_OK : MIS_STATUS_OUT_OF_MEMORY;
}
mis_status upload(void* ctx,mis_engine_texture* raw,const mis_rgba_frame* f){
    auto& img=*reinterpret_cast<Image*>(raw);
    img.grant=*static_cast<Target*>(ctx);
    ComPtr<ID3D11Device> dev;
    img.grant.original->GetDevice(&dev);
    if(!dev || FAILED(dev->GetDeviceRemovedReason()))return MIS_STATUS_RESOURCE_ERROR;
    D3D11_TEXTURE2D_DESC d{};
    d.Width=f->width; d.Height=f->height; d.MipLevels=d.ArraySize=d.SampleDesc.Count=1;
    d.Format=DXGI_FORMAT_R8G8B8A8_UNORM; d.Usage=D3D11_USAGE_IMMUTABLE;
    d.BindFlags=D3D11_BIND_SHADER_RESOURCE;
    D3D11_SUBRESOURCE_DATA data{f->pixels,f->stride,0};
    ComPtr<ID3D11Texture2D> texture;
    if(FAILED(dev->CreateTexture2D(&d,&data,&texture)) ||
       FAILED(dev->CreateShaderResourceView(texture.Get(),nullptr,&img.view)) ||
       FAILED(dev->GetDeviceRemovedReason()))return MIS_STATUS_RESOURCE_ERROR;
    return MIS_STATUS_OK;
}
mis_status attach(void*,mis_engine_texture* raw,void*,mis_engine_binding** out){
    auto img=reinterpret_cast<Image*>(raw);
    *out=nullptr;
    if(!ops.install(img->grant,img->view.Get()))return MIS_STATUS_RESOURCE_ERROR;
    img->slot=staging;
    staging->attached=img;
    *out=reinterpret_cast<mis_engine_binding*>(img);
    return MIS_STATUS_OK;
}
void detach(void*,mis_engine_binding* raw){
    auto img=reinterpret_cast<Image*>(raw);
    if(!img->slot || !img->slot->attached)return;
    img->slot->attached=nullptr;
    if(ops.restore(img->grant,img->view.Get())==Restore::fault)fault=true;
}
void destroy(void*,mis_engine_texture* raw){delete reinterpret_cast<Image*>(raw);}
Target pending{};
const mis_surface_backend backend{MIS_SURFACE_BACKEND_ABI,sizeof(mis_surface_backend),
    &pending,create,upload,attach,detach,destroy};

int present(const char* key,uint32_t w,uint32_t h,const void* rgba,void** out){
    if(!here() || life::fenced() || busy || fault || !key || !*key || !out || *out || !rgba ||
       !w || !h || w>4096 || h>4096 || uint64_t(w)*h>4194304 ||
       issued>=0x0000ffffffffffffULL)return 0;
    Guard lock;
    struct Clear {~Clear(){staging=nullptr;pending={};}} clear;
    auto& g=pending;
#ifdef MIS_FILM_SOURCE
    g.width=w;g.height=h;
#endif
    if(!ops.resolve(key,g) || !g.world || !g.revision || !g.audience || !g.caller ||
       !g.windows || g.distinctAudiences!=1 || !g.dedicated || !g.complete ||
       !g.localSinglePlayer || !g.dispatch || !g.original || g.width!=w || g.height!=h)return 0;
#ifdef MIS_JOINT_VIEWS
    if(!life::publishable(g.world))return 0;
#endif
    for(auto& entry:live){
        if(entry.key==key || entry.attached->grant.original.Get()==g.original.Get())return 0;
    }
    try {live.push_back(Slot{key});}catch(...){return 0;}
    staging=&live.back();
    struct Rollback {~Rollback(){if(!live.back().surface)live.pop_back();}} rollback;
    mis_surface* s=nullptr;
    if(mis_surface_create_backed(w,h,&backend,&s)!=MIS_STATUS_OK)return 0;
    mis_rgba_frame frame{static_cast<const uint8_t*>(rgba),w,h,w*4};
    if(mis_surface_update_rgba(s,&frame)!=MIS_STATUS_OK ||
       mis_surface_flush(s,nullptr)!=MIS_STATUS_OK ||
       mis_surface_attach(s,&pending)!=MIS_STATUS_OK){
        mis_surface_release(s); return 0;
    }
    staging->surface=s;
    staging->cookie=*out=reinterpret_cast<void*>(0x4d53000000000000ULL | ++issued);
    return 1;
}
bool release_slot(std::list<Slot>::iterator it) noexcept {
    auto img=it->attached;
    if(img && ops.restore(img->grant,img->view.Get())==Restore::fault)return false;
    it->attached=nullptr;
    mis_surface_release(it->surface);
    live.erase(it);
    return true;
}
void close(void* id){
#ifdef MIS_JOINT_VIEWS
    if(!life::current())return;
#endif
    if(!here() || !id || busy)return;
    Guard lock;
    for(auto it=live.begin();it!=live.end();++it){
        if(it->cookie==id){release_slot(it);return;}
    }
}
}
bool prepare(Provider p) noexcept {
    if(sealed || owner || !p.preInvalidate || !p.renderOwner ||
       !p.resolve || !p.install || !p.restore)return false;
    ops=p; owner=GetCurrentThreadId(); return true;
}
void bind(mis_host& h){
    sealed=true;
    if(h.abi==MIS_ABI && !h.present && !h.close_surface && here() && !fault){
        h.present=present; h.close_surface=close;
    }
}
// A failed close retains the grant. Retry before the corresponding native window leaves.
bool withdraw_film(std::string_view sprite) noexcept {
    if(!here() || busy)return false;
    Guard lock;
    for(auto it=live.begin();it!=live.end();++it)
        if(it->key==sprite)return release_slot(it);
    return true;
}
bool invalidate() noexcept {
    if(!here() || busy)return false;
    Guard lock;
    bool ok=!fault;
    for(auto it=live.begin();it!=live.end();){
        if(!release_slot(it++))ok=false;
    }
    return ok;
}
bool shutdown() noexcept {
    if(!here() || busy)return false;
    const bool ok=invalidate();
    if(!ok)return false;
    owner=0; ops={}; sealed=true;
    return ok;
}
bool stop_startup() noexcept {
    return owner.load() ? shutdown() : !fault;
}
}

