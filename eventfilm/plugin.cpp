// SPDX-License-Identifier: MPL-2.0
#define MIS_BUILD_PLUGIN
#include <mis/mis.h>
#include <mis/event_media.h>
#include "player.h"
#include <windows.h>
#include <cstring>
#include <memory>
#include <map>
#include <utility>

extern "C" __declspec(dllexport) const char* mis_film_catalog_path() noexcept { return "mis/event_media"; }

namespace {
using namespace media39;
mis_host api{};
mis::files::OpenRange reader{};
DWORD owner{};
using WorkName=const char* (*)(size_t) noexcept;
WorkName work_name{};
using Catalog=std::unique_ptr<mis_event_media_catalog,decltype(&mis_event_media_release)>;
std::map<size_t,Catalog> catalogs;
std::string scoped(size_t work,const char* path){
    return "mis/"+std::to_string(work)+"/"+path;
}
bool active{},busy{};
uint64_t highest{};
bool fetch(const char* path,Bytes& bytes){
    return api.read_file(path,[](const void* p,size_t n,void* dst){
        if(!n)return;
        auto src=static_cast<const unsigned char*>(p);
        static_cast<Bytes*>(dst)->assign(src,src+n);
    },&bytes);
}
mis_status list(void*,const char* dir,mis_resource_path_callback cb,void* ctx){
    return api.list(dir,cb,ctx)?MIS_STATUS_OK:MIS_STATUS_RESOURCE_ERROR;
}
mis_status read(void*,const char* path,const uint8_t** data,size_t* n,void** allocation){
    auto b=std::make_unique<Bytes>();
    if(!fetch(path,*b))return MIS_STATUS_RESOURCE_ERROR;
    *data=b->data();*n=b->size();*allocation=b.release();
    return MIS_STATUS_OK;
}
void release(void*,void* b){delete static_cast<Bytes*>(b);}
struct Stream {
    Stream()=default;
    Stream(const Stream&)=delete;
    Stream& operator=(const Stream&)=delete;
    ~Stream(){clear();}
    Player* player{};
    void* surface{};
    uint64_t last{};
    uint32_t width{},height{};
    const char* selected{};
    const char* resource{};
    void close_image(){
        if(surface)api.close_surface(std::exchange(surface,nullptr));
    }
    void clear(){
        stop(player);
        close_image();
        selected=nullptr;
    }
    void start(const char* key,float gain,size_t work){
        auto found=catalogs.find(work);
        if(found==catalogs.end())return;
        auto catalog=found->second.get();
        for(size_t i=0;i<mis_event_media_count(catalog);++i){
            mis_event_media_entry item{};
            if(mis_event_media_get(catalog,i,&item)!=MIS_STATUS_OK || strcmp(key,item.picture_key))continue;
            resource=item.resource_path;
            Range data{};
            if(!reader || !reader(scoped(work,resource).c_str(),&data)){
                report("Mod {} {}:{} cannot open movie {} through the mounted reader",work_name(work),item.source_file,item.source_line,resource);
                return;
            }

            last=UINT64_MAX;
            player=open(data,resource,item.loop!=0,gain,width,height);
            if(player)selected=item.picture_key;
            return;
        }
    }
    void draw(float gain){
        if(!player)return;
        Frame f{};
        switch(latest(player,f,gain)){
        case State::waiting:return;
        case State::failed:clear();return;
        case State::ended:stop(player);return; // retain last image until withdrawal
        case State::frame:break;
        }
        if(last==f.pts_us)return;
        close_image();
        if(!api.present(selected,width,height,f.rgba,&surface) || !surface){
            report("{} {}x{}: host could not present surface for {}",resource,width,height,selected);
            clear();return;
        }
        last=f.pts_us;
        visible(player);
    }
};
std::map<uint64_t,Stream> streams;
void end(){
    active=false;
    streams.clear();
    catalogs.clear();
    highest=0;
}
void begin(){
    end();
    mis_resource_provider provider{1,sizeof(provider),nullptr,list,read,release};
    mis_event_media_error error{};
    try {
        for(size_t i=0;work_name && work_name(i);++i){
            mis_event_media_catalog* catalog{};
            auto dir=scoped(i,mis_film_catalog_path());
            if(mis_event_media_scan(&provider,dir.c_str(),&catalog,&error)!=MIS_STATUS_OK)continue;
            Catalog owned(catalog,mis_event_media_release);
            catalogs.emplace(i,std::move(owned));
        }
        active=!catalogs.empty();
        if(!active)report("{}: {}",mis_film_catalog_path(),error.message);
    }catch(...){report("{}: catalog construction failed",mis_film_catalog_path());end();}
}

}
extern "C" void mis_plugin(const mis_host* h){
    if(owner || !h || h->abi!=MIS_ABI || !h->on_world || !h->list || !h->read_file ||
       !h->present || !h->close_surface)return;
    owner=GetCurrentThreadId();
    api=*h;
    api.on_world(begin,end);
}
extern "C" __declspec(dllexport) void mis_film_reader(mis::files::OpenRange fn,WorkName names) noexcept {
    if(!reader){reader=fn;work_name=names;}
}
// Match only the definition of this native event_picture. Reject ambiguous aliases.
// The returned catalog string is borrowed until the world ends.
using Lookup=const void* (*)(const char*) noexcept;
extern "C" __declspec(dllexport) const char* mis_film_match(const void* definition,Lookup lookup,size_t work) noexcept {
    if(owner!=GetCurrentThreadId() || busy || !active || !definition || !lookup)return nullptr;
    busy=true;
    struct Reset {~Reset(){busy=false;}} reset;
    auto found=catalogs.find(work);
    if(found==catalogs.end())return nullptr;
    auto catalog=found->second.get();
    const char* result=nullptr;
    for(size_t i=0;i<mis_event_media_count(catalog);++i){
        mis_event_media_entry item{};
        if(mis_event_media_get(catalog,i,&item)!=MIS_STATUS_OK)return nullptr;
        if(lookup(item.picture_key)==definition){
            if(result)return nullptr;
            result=item.picture_key;
        }
    }
    return result;
}
// Private delivery only. Null key withdraws synchronously before loss.
// A serial belongs to one continuously visible, authorized sprite cohort.
extern "C" __declspec(dllexport) bool mis_film_frame(const char* key,uint64_t serial,float gain,size_t work) noexcept {
    if(owner!=GetCurrentThreadId() || busy)return false;
    busy=true;
    struct Reset {~Reset(){busy=false;}} reset;
    try {
        if(!key){
            if(serial)streams.erase(serial);
            else streams.clear();
            return true;
        }
        if(!active || !*key || !serial){
            streams.erase(serial);
            return true;
        }
        auto it=streams.find(serial);
        if(it==streams.end()){
            if(serial<=highest)return true;
            highest=serial;
            it=streams.try_emplace(serial).first;
            it->second.start(key,gain,work);
        }
        auto& stream=it->second;
        if(!stream.selected || strcmp(key,stream.selected))streams.erase(it);
        else stream.draw(gain);
        return true;
    }catch(...){streams.erase(serial);return false;}
}
