// SPDX-License-Identifier: MPL-2.0
#define MIS_BUILD_PLUGIN
#include <mis/mis.h>
#include <mis/event_media.h>
#include "player.h"
#include <windows.h>
#include <cstring>
#include <string_view>
#include <memory>
#include <utility>

namespace {
using namespace media39;
mis_host api{};
DWORD owner{};
mis_event_media_catalog* catalog{};
Player* player{};
void* surface{};
uint64_t occurrence{}, last{};
uint32_t width{},height{};
bool active{},busy{};
const char* selected{};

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
void close_image(){
    if(surface)api.close_surface(std::exchange(surface,nullptr));
}
void clear(){
    stop(player);
    close_image();
    selected=nullptr;
}
void end(){
    active=false;
    clear();
    if(catalog)mis_event_media_release(std::exchange(catalog,nullptr));
    occurrence=0;
}
void begin(){
    end();
    mis_resource_provider provider{1,sizeof(provider),nullptr,list,read,release};
    mis_event_media_error error{};
    try {
        active=mis_event_media_scan(&provider,"mis/event_media",&catalog,&error)==MIS_STATUS_OK;
    }catch(...){end();}
}
void start(const char* key,float gain){
    for(size_t i=0;i<mis_event_media_count(catalog);++i){
        mis_event_media_entry item{};
        if(mis_event_media_get(catalog,i,&item)!=MIS_STATUS_OK || strcmp(key,item.picture_key))continue;
        std::string_view path(item.resource_path);
        if(!path.starts_with("mis/event_videos/") || !path.ends_with(".mjf"))return;
        Bytes data;
        if(!fetch(item.resource_path,data) || data.size()<16)return;
        memcpy(&width,data.data()+4,4);
        memcpy(&height,data.data()+8,4);
        selected=item.picture_key;
        last=UINT64_MAX;
        player=open(std::move(data),item.loop!=0,gain);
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
}
extern "C" void mis_plugin(const mis_host* h){
    if(owner || !h || h->abi!=MIS_ABI || !h->on_world || !h->list || !h->read_file ||
       !h->present || !h->close_surface)return;
    owner=GetCurrentThreadId();
    api=*h;
    api.on_world(begin,end);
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
        if(!active || !key || !*key || !serial || !(gain>=0 && gain<=1)){
            clear();
            return true;
        }
        if(serial>occurrence){
            clear();
            occurrence=serial;
            start(key,gain);
        }
        if(serial!=occurrence || !selected || strcmp(key,selected))clear();
        else draw(gain);
        return true;
    }catch(...){clear();return false;}
}
