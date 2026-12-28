// SPDX-License-Identifier: MIT
#pragma once
#include "spatial_provider.h"
#include "spatial_words.h"
#include <windows.h>
#include <nlohmann/json.hpp>
#include <map>

namespace camera::spatial::studio {
using Json = nlohmann::json;
using provider::source;
using provider::View;

// One connection, one local preview. No simulation grant or SDK call handles.
inline script::Player preview;
inline std::map<std::string, Subject> catalog;
inline std::vector<script::Key> work;
inline std::string scope, take;
inline uint64_t serial{}, visit{};
inline double now;
inline bool occupied() noexcept {
    return preview.busy()
#ifdef MIS_CAMERA_LOCAL
        || camera::local::active()
#endif
        ;
}
inline Json point(Point p) { return {p.x,p.y,p.z}; }
inline Json observation(const View& v) {
    auto p=v.pose;
    return {{"scope",scope},{"system",v.system},{"eye",point(v.eye)},
            {"target",point(p.centre)},{"yaw",p.yaw},{"pitch",p.pitch},
            {"distance",p.distance},{"take",take},{"active",preview.busy()},
            {"segment",preview.segment()},{"elapsed",preview.position(now)},
            {"script",script::player.busy()}};
}
inline void clear(bool leaving) noexcept {
    if(leaving) preview.leave();
    else { preview.stop(); preview.frame(now); }
    ++visit;
    catalog.clear(); work.clear(); scope.clear(); take.clear();
}
inline std::string identity(const View& v) {
    return std::to_string(v.world)+"."+std::to_string(v.system)+"."+std::to_string(v.observer)+"."+std::to_string(visit);
}
inline Json command(const Json& q) {
    View v{};
    if(!source().inspect(v)) return {{"error","no local system"}};
    const auto id=identity(v);
    const auto op=q.at("op").get<std::string>();
    if(op=="list"){
        Json rows=Json::array();
        std::map<std::string,Subject> next;
        struct Context { Json& rows; decltype(next)& refs; } ctx{rows,next};
        scope=id;
        if(!source().enumerate(&ctx,[](void* ptr,Subject s,const char* type,Point p){
            auto& c=*static_cast<Context*>(ptr);
            if(!detail::finite(p)) return;
            auto ref=scope+"/"+type+"/"+std::to_string(s.id);
            c.refs.emplace(ref,s);
            Subject body{};
            float angle{};
            Json heading=nullptr;
            if(script::facing && script::facing(s,body,angle) && std::isfinite(angle))
                heading=angle;
            c.rows.push_back({{"ref",ref},{"kind",type},{"position",point(p)},{"heading",heading}});
        })) return {{"error","catalog unavailable"}};
        catalog.swap(next);
        return {{"scope",scope},{"subjects",rows}};
    }
    if(op=="read"){ auto state=observation(v);state["scope"]=id;return state; }
    if(scope!=id) return {{"error","list this scene first"}};
    if(op=="stop" || op=="replay" || op=="replace"){
        if(take.empty() || q.at("take")!=take) return {{"error","stale take"}};
        if(op=="stop"){
            preview.stop(); preview.frame(now);
            if(!source().inspect(v))return {{"error","readback unavailable"}};
            return observation(v);
        }
    } else if(op!="preview" || preview.busy()) return {{"error","unknown operation or busy"}};
    if(script::player.busy() || (script::other_busy && !preview.busy() && script::other_busy()))
        return {{"error","camera in use"}};
    std::vector<script::Key> next;
    if(op=="replay") next=work;
    else {
        auto& shots=q.at("shots");
        if(!shots.is_array() || shots.empty())return {{"error","empty timeline"}};
        for(auto& item:shots) {
            try {
                script::Key k{};
                auto& s=k.end;
                s.anchor.object=catalog.at(item.at("anchor").get<std::string>());
                s.target.object=catalog.at(item.at("target").get<std::string>());
                s.distance=item.at("distance").get<float>();
                s.yaw=item.at("yaw").get<float>();
                s.pitch=item.at("pitch").get<float>();
                s.seconds=item.at("seconds").get<double>();
                if(!std::isfinite(s.seconds)||s.seconds<=0)throw std::invalid_argument("seconds");
                auto offset=[&](const std::string& key){
                    return Point{item.value(key+"_x",0.f),item.value(key+"_y",0.f),item.value(key+"_z",0.f)};
                };
                s.anchor.offset=offset("anchor");
                s.target.offset=offset("target");
                if(item.contains("yaw_space") &&
                   (item.at("yaw_space")!="anchor" || !k.relative(false)))
                    return {{"error","anchor heading unavailable"},{"segment",next.size()},{"field","yaw_space"}};
                const auto mode=item.value("transition",std::string("arc"));
                if(mode=="cut")k.opening=s;
                else if(mode!="arc")throw std::invalid_argument("transition");
                next.push_back(k);
            } catch(...) { return {{"error","bad field or reference"},{"segment",next.size()}}; }
        }
    }
    if(next.empty())return {{"error","no work"}};
    for(size_t i=0;i<next.size();++i){
        Pose p{};
        Shot live{};
        if(!next[i].live_end(live) || !solve(live,native::resolve,nullptr,p))
            return {{"error","invalid pose or invisible object"},{"segment",i}};
    }
    auto copy=next;
    preview.load(std::move(copy)); preview.frame(now);
    if(!preview.busy())return {{"error","camera acquisition or first sample failed"}};
    work.swap(next);take=std::to_string(++serial);
    return {{"take",take},{"state","accepted"}};
}

// Nonblocking byte pipe. The owner thread never waits for a client.
inline HANDLE pipe=INVALID_HANDLE_VALUE;
inline std::string input,output,secret;
inline bool connected{};
inline void reset(bool leaving) noexcept {
    clear(leaving);
    if(pipe!=INVALID_HANDLE_VALUE) CloseHandle(pipe);
    pipe=INVALID_HANDLE_VALUE;connected=false;input.clear();output.clear();
}
inline void frame() noexcept try {
    using namespace std::chrono;
    now=duration<double>(steady_clock::now().time_since_epoch()).count();
    if(pipe==INVALID_HANDLE_VALUE){
        wchar_t key[33]{};
        if(GetEnvironmentVariableW(L"MIS_LENS",key,33)!=32 ||
           wcsspn(key,L"0123456789abcdef")!=32)return;
        secret.clear();
        for(auto i=16;i<32;++i)secret.push_back(static_cast<char>(key[i]));
        key[16]=0;
        auto name=std::wstring(LR"(\\.\pipe\mis-lens-)")+key;
        pipe=CreateNamedPipeW(name.c_str(),PIPE_ACCESS_DUPLEX|FILE_FLAG_FIRST_PIPE_INSTANCE,
             PIPE_TYPE_BYTE|PIPE_NOWAIT|PIPE_REJECT_REMOTE_CLIENTS,1,0,0,0,nullptr);
        if(pipe==INVALID_HANDLE_VALUE)return;
    }
    if(!connected){
        if(!ConnectNamedPipe(pipe,nullptr) && GetLastError()!=ERROR_PIPE_CONNECTED){
            if(GetLastError()!=ERROR_PIPE_LISTENING)reset(false);
            return;
        }
        connected=true;
    }
    View v{};
    if(!scope.empty() && (!source().inspect(v)||identity(v)!=scope))clear(true);
    preview.frame(now);
    DWORD ready{},n{};
    if(!PeekNamedPipe(pipe,nullptr,0,nullptr,&ready,nullptr)){reset(false);return;}
    if(output.empty() && ready){
        auto old=input.size();
        input.resize(old+ready);
        if(!ReadFile(pipe,input.data()+old,ready,&n,nullptr)){reset(false);return;}
        input.resize(old+n);
        if(!input.empty() && input.back()=='\n'){
            try {
                auto q=Json::parse(input);
                if(q.at("session")!=secret){reset(false);return;}
                output=command(q).dump()+"\n";
            }
            catch(...){output="{\"error\":\"invalid request\"}\n";}
            input.clear();
        }
    }
    if(!output.empty()){
        if(!WriteFile(pipe,output.data(),DWORD((std::min)(output.size(),size_t(MAXDWORD))),&n,nullptr)){
            reset(false);return;
        }
        output.erase(0,n);
    }
} catch(...) { reset(false); }
}
