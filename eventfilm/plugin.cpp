// SPDX-License-Identifier: MPL-2.0
#define MIS_BUILD_PLUGIN
#include <mis/mis.h>
#include <mis/event_media.h>
#include "player.h"
#include <windows.h>
#include <cstring>
#include <string_view>
#include <memory>
#include <map>
#include <utility>

extern "C" __declspec(dllexport) const char* mis_film_catalog_path() noexcept { return "mis/event_media"; }
extern "C" __declspec(dllexport) const char* mis_film_stream_path() noexcept { return "mis/event_videos"; }
extern "C" __declspec(dllexport) const char* mis_film_extension() noexcept { return ".mjf"; }

namespace {
using namespace media39;
mis_host api{};
mis::files::OpenRange reader{};
DWORD owner{};
mis_event_media_catalog* catalog{};
bool active{},busy{};
uint64_t highest{};
bool fetch(const char* path,Bytes& bytes){
    return api.read_file(path,[](const void* p,size_t n,void* dst){
        auto src=static_cast<const unsigned char*>(p);
        static_cast<Bytes*>(dst)->assign(src,src+n);
    },&bytes) && !bytes.empty();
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
    void close_image(){
        if(surface)api.close_surface(std::exchange(surface,nullptr));
    }
    void clear(){
        stop(player);
        close_image();
        selected=nullptr;
    }
    void start(const char* key,float gain){
        for(size_t i=0;i<mis_event_media_count(catalog);++i){
            mis_event_media_entry item{};
            if(mis_event_media_get(catalog,i,&item)!=MIS_STATUS_OK || strcmp(key,item.picture_key))continue;
            std::string_view path(item.resource_path);
            const std::string_view dir=mis_film_stream_path();
            if(!path.starts_with(dir)||path.size()<=dir.size()||path[dir.size()]!='/'||
               !path.ends_with(mis_film_extension()))return;
            Range data{};
            if(!reader || !reader(item.resource_path,&data))return;

            last=UINT64_MAX;
            player=open(data,item.loop!=0,gain,width,height);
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
        if(!api.present(selected,width,height,f.rgba,&surface) || !surface){clear();return;}
        last=f.pts_us;
        visible(player);
    }
};
std::map<uint64_t,Stream> streams;
void end(){
    active=false;
    streams.clear();
    if(catalog)mis_event_media_release(std::exchange(catalog,nullptr));
    highest=0;
}
void begin(){
    end();
    mis_resource_provider provider{1,sizeof(provider),nullptr,list,read,release};
    mis_event_media_error error{};
    try {
        active=mis_event_media_scan(&provider,mis_film_catalog_path(),&catalog,&error)==MIS_STATUS_OK;
    }catch(...){end();}
}

}
extern "C" void mis_plugin(const mis_host* h){
    if(owner || !h || h->abi!=MIS_ABI || !h->on_world || !h->list || !h->read_file ||
       !h->present || !h->close_surface)return;
    owner=GetCurrentThreadId();
    api=*h;
    api.on_world(begin,end);
}
extern "C" __declspec(dllexport) void mis_film_reader(mis::files::OpenRange fn) noexcept {
    if(!reader)reader=fn;
}
// Match only the definition of this native event_picture. Reject ambiguous aliases.
// The returned catalog string is borrowed until the world ends.
using Lookup=const void* (*)(const char*) noexcept;
extern "C" __declspec(dllexport) const char* mis_film_match(const void* definition,Lookup lookup) noexcept {
    if(owner!=GetCurrentThreadId() || busy || !active || !definition || !lookup)return nullptr;
    busy=true;
    struct Reset {~Reset(){busy=false;}} reset;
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
extern "C" __declspec(dllexport) bool mis_film_frame(const char* key,uint64_t serial,float gain) noexcept {
    if(owner!=GetCurrentThreadId() || busy)return false;
    busy=true;
    struct Reset {~Reset(){busy=false;}} reset;
    try {
        if(!key){
            if(serial)streams.erase(serial);
            else streams.clear();
            return true;
        }
        if(!active || !*key || !serial || !(gain>=0 && gain<=1)){
            streams.erase(serial);
            return true;
        }
        auto it=streams.find(serial);
        if(it==streams.end()){
            if(serial<=highest)return true;
            highest=serial;
            it=streams.try_emplace(serial).first;
            it->second.start(key,gain);
        }
        auto& stream=it->second;
        if(!stream.selected || strcmp(key,stream.selected))streams.erase(it);
        else stream.draw(gain);
        return true;
    }catch(...){streams.erase(serial);return false;}
}
