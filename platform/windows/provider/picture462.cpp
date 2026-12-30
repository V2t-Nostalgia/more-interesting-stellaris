// SPDX-License-Identifier: MPL-2.0
#include "bridge.h"
#include <vector>
#include <atomic>
#include <cstring>
#include <utility>
namespace mis::picture462 {
namespace {
unsigned W{},H{};
using Bytes=std::vector<unsigned char>;
using Texture=ID3D11Texture2D;
using Device=ID3D11Device;
using ordinary462::detail::at;
struct Binding {
    Identity identity{};
    Picture original{};
    uint64_t revision{};
    void* wrapper{};
    View* installed{};
    View* input{};
};
struct PerWindow {
    Binding binding;
    unsigned width{},height{};

    Target held{};
    ComPtr<View> input;
};
std::map<uint64_t,PerWindow> bindings;
Binding state{};
bool choose(uint64_t token) noexcept {
    if(!film462::select_receipt(token))return false;
    auto it=bindings.find(token);
    if(it==bindings.end())return false;
    state=it->second.binding;W=it->second.width;H=it->second.height;
    return true;
}
std::atomic<DWORD> owner{};
bool busy{};
struct Guard {Guard(){busy=true;} ~Guard(){busy=false;}};
bool here() noexcept {return owner.load()==GetCurrentThreadId() && !busy;}
bool same(const Picture& a,const Picture& b) noexcept {
    return a.texture==b.texture && a.effective==b.effective && a.srv==b.srv &&
           a.width==b.width && a.height==b.height;
}
bool matches(const Target& t) noexcept {
    const auto& id=state.identity;
    return t.world && t.world==id.world && t.revision && t.revision==state.revision &&
        t.caller==id.receipt && t.audience==reinterpret_cast<uintptr_t>(id.n.country) &&
        t.windows==1 && t.distinctAudiences==1 && t.dedicated && t.complete &&
        t.localAudience && t.dispatch && t.width==W && t.height==H &&
        t.original.Get()==state.original.srv;
}
bool valid(const Identity& expected,const Picture& original) noexcept {
    Identity i{};Picture p{};
    return engine::inspect(i,p,true) && i==expected && same(p,original);
}
bool get(View* view,Device* dev,unsigned w,unsigned h,DXGI_FORMAT format,
         ComPtr<Texture>& texture) noexcept {
    if(!view || !dev || dev->GetDeviceRemovedReason()!=S_OK)return false;
    ComPtr<ID3D11Resource> r;view->GetResource(&r);
    if(!r || FAILED(r.As(&texture)))return false;
    ComPtr<Device> d;texture->GetDevice(&d);
    D3D11_TEXTURE2D_DESC desc{};texture->GetDesc(&desc);
    D3D11_SHADER_RESOURCE_VIEW_DESC srv{};view->GetDesc(&srv);
    return d.Get()==dev && desc.Width==w && desc.Height==h && desc.ArraySize==1 &&
        desc.SampleDesc.Count==1 && (desc.BindFlags&D3D11_BIND_SHADER_RESOURCE) &&
        srv.ViewDimension==D3D11_SRV_DIMENSION_TEXTURE2D && !srv.Texture2D.MostDetailedMip &&
        (format==DXGI_FORMAT_UNKNOWN || (desc.Format==format && srv.Format==format && desc.MipLevels==1));
}
bool read(Device* dev,Texture* texture,Bytes& pixels){
    D3D11_TEXTURE2D_DESC d{};texture->GetDesc(&d);
    d.Usage=D3D11_USAGE_STAGING;d.BindFlags=0;d.MiscFlags=0;d.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
    ComPtr<Texture> staging;
    if(FAILED(dev->CreateTexture2D(&d,nullptr,&staging)))return false;
    ComPtr<ID3D11DeviceContext> c;dev->GetImmediateContext(&c);
    if(!c)return false;
    const size_t pitch=size_t(d.Width)*4;
    pixels.resize(pitch*d.Height);
    c->CopyResource(staging.Get(),texture);
    D3D11_MAPPED_SUBRESOURCE m{};
    if(FAILED(c->Map(staging.Get(),0,D3D11_MAP_READ,0,&m)))return false;
    const bool ok=m.pData && m.RowPitch>=pitch;
    if(ok)for(unsigned y=0;y<d.Height;++y)
        memcpy(pixels.data()+pitch*y,static_cast<unsigned char*>(m.pData)+size_t(m.RowPitch)*y,pitch);
    c->Unmap(staging.Get(),0);
    return ok && dev->GetDeviceRemovedReason()==S_OK;
}
bool resolve(const char* key,Target& t) noexcept {
    if(!here())return false;
    try{bindings.try_emplace(film462::receipt());}catch(...){return false;}
    if(!choose(film462::receipt()) || state.wrapper || !key || media::film::key!=key || state.revision==UINT64_MAX)return false;
    Guard guard;
    Identity id{};Picture p{};
    if(!engine::inspect(id,p,true) || !id.world || !id.receipt || !id.n.country ||
       !p.texture || !p.effective || !p.srv || !p.width || !p.height ||
       p.width>4096 || p.height>4096 || uint64_t(p.width)*p.height>4194304)return false;

    for(auto& [token,entry]:bindings){
        auto obj=entry.binding.wrapper;
        if(obj && (p.texture==obj || p.effective==obj || p.srv==entry.binding.installed))return false;
    }
    ComPtr<Device> dev;p.srv->GetDevice(&dev);
    ComPtr<Texture> original;
    if(!get(p.srv,dev.Get(),p.width,p.height,DXGI_FORMAT_UNKNOWN,original))return false;
    W=t.width;H=t.height;
    state={id,p,state.revision+1};
    t={id.world,state.revision,reinterpret_cast<uintptr_t>(id.n.country),id.receipt,
       1,1,true,true,session::local_audience(id.n.country),true,W,H,{}};
    t.original=p.srv;bindings.at(id.receipt)={state,W,H};
    return true;
}
struct Pending {
    void* ptr;
    ~Pending(){if(ptr)engine::release(ptr);}
};
bool install(const Target& t,View* v) noexcept {
    if(!here() || !choose(t.caller) || !v || state.wrapper || !matches(t) || v==t.original.Get())return false;
    Guard guard;
    try{
        auto& id=state.identity;
        auto& p=state.original;
        if(!valid(id,p))return false;
        ComPtr<Device> dev;t.original->GetDevice(&dev);
        ComPtr<Texture> input,original;
        if(!get(v,dev.Get(),W,H,DXGI_FORMAT_R8G8B8A8_UNORM,input) ||
           !get(p.srv,dev.Get(),p.width,p.height,DXGI_FORMAT_UNKNOWN,original))return false;
        Bytes rgba;
        if(!read(dev.Get(),input.Get(),rgba))return false;
        Bytes bgra(size_t(p.width)*p.height*4);
        const unsigned fw=std::min(p.width,std::max(1u,p.height*W/H));
        const unsigned fh=std::min(p.height,std::max(1u,p.width*H/W));
        for(size_t i=3;i<bgra.size();i+=4)bgra[i]=255;
        for(unsigned y=0;y<fh;++y)for(unsigned x=0;x<fw;++x){
            auto a=rgba.data()+4*((y*H/fh)*W+x*W/fw);
            auto b=bgra.data()+4*((y+(p.height-fh)/2)*p.width+x+(p.width-fw)/2);
            b[0]=a[2];b[1]=a[1];b[2]=a[0];b[3]=a[3];
        }
        if(!valid(id,p))return false;
        void* obj=engine::create(id.context,p.width,p.height);
        if(!obj || obj==p.texture || obj==p.effective)return false;
        Pending pending{obj};
        View* srv=at<View*>(obj);
        ComPtr<Texture> dynamic;
        if(at(obj,0x18) || !get(srv,dev.Get(),p.width,p.height,DXGI_FORMAT_B8G8R8A8_UNORM,dynamic) ||
           dynamic.Get()==original.Get() || at(obj,8)!=static_cast<ID3D11Resource*>(dynamic.Get()))return false;
        D3D11_TEXTURE2D_DESC d{};dynamic->GetDesc(&d);
        if(d.Usage!=D3D11_USAGE_DYNAMIC || !(d.CPUAccessFlags&D3D11_CPU_ACCESS_WRITE))return false;
        engine::upload(id.context,bgra.data(),p.width,p.height,obj);
        Bytes actual;
        if(!read(dev.Get(),dynamic.Get(),actual) || actual!=bgra || at<View*>(obj)!=srv ||
           at(obj,0x18) || !valid(id,p) || !engine::swap(id,p.texture,obj))return false;
        state.wrapper=std::exchange(pending.ptr,nullptr);
        state.installed=srv;state.input=v;
        bindings.at(t.caller)={state,W,H};
        char msg[192]{};
        snprintf(msg,sizeof msg,"film surface W=%u E=%u serial=%llu country=%u definition=%u",
                 id.n.windowNumber,id.n.eventNumber,id.receipt,at<uint32_t>(id.n.country,0x20),
                 id.n.definitionNumber);
        diagnostic(msg);
        return true;
    }catch(...){return false;}
}

const Identity* withdrawing{};
Restore attempt(const Target& t,View* v) noexcept {
    if(!here())return Restore::fault;
    auto entry=bindings.find(t.caller);
    if(entry==bindings.end())return Restore::fault;
    state=entry->second.binding;W=entry->second.width;H=entry->second.height;
    if(!here() || !state.wrapper || !matches(t) || !v || v!=state.input)return Restore::fault;
    Guard guard;
    withdrawing=&state.identity;
    struct Reset {~Reset(){withdrawing=nullptr;}} reset;
    Identity id{};Picture now{};
    if(!engine::inspect(id,now,false) || id!=state.identity)return Restore::fault;
    auto& p=state.original;
    auto obj=state.wrapper;

    if(now.texture!=obj || now.effective!=obj || now.srv!=state.installed ||
       at<Ptr>(p.texture,0x18)!=(p.texture==p.effective?nullptr:p.effective) ||
       at<View*>(p.effective)!=p.srv || !engine::swap(id,obj,p.texture))return Restore::fault;
    engine::release(obj);
    state={{},{},state.revision};bindings.at(t.caller)={state,W,H};
    return Restore::restored;
}
Restore restore(const Target& t,View* v) noexcept {
    auto result=attempt(t,v);
    if(result!=Restore::fault || !here())return result;
    auto it=bindings.find(t.caller);
    if(it==bindings.end())return result;
    auto& entry=it->second;
    state=entry.binding;W=entry.width;H=entry.height;
    if(!state.wrapper || !matches(t) || !v || v!=state.input)return result;
    entry.held=t;
    entry.input=v;
    diagnostic("film surface retained by provider");
    return Restore::displaced;
}
bool finish(uint64_t token) noexcept {
    auto it=bindings.find(token);
    if(it==bindings.end())return true;
    auto& entry=it->second;
    if(entry.input){

        auto grant=entry.held;
        auto input=entry.input;
        if(attempt(grant,input.Get())!=Restore::restored)return false;
    }
    if(entry.binding.wrapper)return false;
    bindings.erase(it);
    return true;
}
}
media::Provider provider(bool preInvalidate,bool renderOwner) noexcept {
    DWORD empty=0;
    if(!preInvalidate || !renderOwner || !owner.compare_exchange_strong(empty,GetCurrentThreadId()))return {};
    return {preInvalidate,renderOwner,resolve,install,restore};
}
}
