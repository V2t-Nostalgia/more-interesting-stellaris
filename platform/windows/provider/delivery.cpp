// SPDX-License-Identifier: MPL-2.0
#include "text/page_text.hpp"
#include <vector>
#include <array>
#include <algorithm>
#include <windows.h>
#include <shlobj.h>
#include <list>
#include <sstream>
#include <cctype>
#include "profile.h"
#include "session.h"
#include "words.h"
#include "media/film.h"
#include "bridge.h"
#include "catalog.h"
#include "session_input.h"
#include "sources.h"
#include <bit>
#include <cstdio>
#include <charconv>
#include "engine462.cpp"
#include <map>
namespace mis::film462 {bool select_receipt(uint64_t) noexcept; uint64_t receipt() noexcept;}
#include "picture462.cpp"
struct PHYSFS_File;
namespace mis::film462 {
using namespace ordinary462;
using namespace ordinary462::detail;
namespace f=media::film;
using Fn=Load;
using File=PHYSFS_File;
#include "reader.inc"
Api api;
bool failure(std::string_view object,const char* reason) noexcept {
    try {
        std::string message(object);
        message+=": ";
        message+=reason;
        for(char& c:message)if(c=='\r'||c=='\n')c=' ';
        diagnostic(message.c_str());
    } catch(...) {}
    return false;
}

std::string gui_token(std::istream&);
namespace films {
namespace fs=std::filesystem;
using namespace session_input;
std::vector<std::string> names,dirs;
std::map<std::string,size_t,std::less<>> events;
const char* name(size_t i) noexcept {return i<names.size()?names[i].c_str():nullptr;}
struct Path {
    size_t work{};
    std::string key;
    explicit Path(std::string_view path){
        if(!path.starts_with("mis/"))throw std::invalid_argument("invalid film path");
        path.remove_prefix(4);
        auto end=path.find('/');
        auto result=std::from_chars(path.data(),path.data()+path.size(),work);
        if(end==path.npos || result.ec!=std::errc{} || result.ptr!=path.data()+end || !name(work))
            throw std::invalid_argument("unknown film work");
        key=path.substr(end+1);
    }
    FilmHandle file() const {return source(key,name(work));}
};
bool same(const char* root,size_t work){
    std::error_code ec;
    return root && fs::equivalent(fs::u8path(root),film_roots[work],ec);
}
const char* origin(const char* path){return name(Path(path).work);}
char** enumerate(const char* path){return api.enumerate(Path(path).key.c_str());}
int directory(const char* path){
    Path p(path);
    auto file=film_roots[p.work]/fs::u8path(p.key);
    if(regular(file,true))return 1;
    return regular(file)?0:-1;
}
struct Input {
    File* mounted{};
    FilmHandle hidden;
    ~Input(){if(mounted)api.close(mounted);}
};
void* open(const char* path){
    Path p(path);
    auto checked=p.file();
    auto root=api.origin(p.key.c_str());
    if(!checked || !root)return nullptr;
    auto in=std::make_unique<Input>();
    if(same(root,p.work)){
        in->mounted=api.open(p.key.c_str());
        if(!in->mounted)return nullptr;
    }else in->hidden=std::move(checked);
    return in.release();
}
long long length(void* ptr){
    auto& in=*static_cast<Input*>(ptr);
    if(in.mounted)return api.length(in.mounted);
    LARGE_INTEGER n{};
    return GetFileSizeEx(in.hidden.get(),&n)?n.QuadPart:-1;
}
long long read(void* ptr,void* dst,unsigned long long n){
    auto& in=*static_cast<Input*>(ptr);
    if(in.mounted)return api.read(in.mounted,dst,n);
    DWORD got{};
    if(!ReadFile(in.hidden.get(),dst,DWORD((std::min)(n,0xffffffffULL)),&got,nullptr))return -1;
    return got;
}
int close(void* ptr){
    std::unique_ptr<Input> in(static_cast<Input*>(ptr));
    return in->mounted?api.close(std::exchange(in->mounted,nullptr)):1;
}
bool accept(std::string_view path,std::string_view bytes){
    auto file=Path(path).file();
    LARGE_INTEGER size{};
    if(!file || !GetFileSizeEx(file.get(),&size) || size.QuadPart!=bytes.size())return false;
    char chunk[16384];
    while(!bytes.empty()){
        DWORD got{};
        if(!ReadFile(file.get(),chunk,DWORD((std::min)(sizeof chunk,bytes.size())),&got,nullptr) ||
           !got || memcmp(chunk,bytes.data(),got))return false;
        bytes.remove_prefix(got);
    }
    return true;
}
void* lease(std::string_view path){return Path(path).file().release();}
bool movie(std::string_view path){return ranged(Path(path).key);}

void index(std::string data,size_t work){
    if(data.starts_with("\xef\xbb\xbf"))data.erase(0,3);
    std::istringstream script(std::move(data));
    bool definition=false;
    size_t depth=0;
    std::string field,last;
    for(;;){
        auto token=gui_token(script);
        if(token.empty())return;
        if(token=="{"){
            if(!depth)definition=last=="=" && (field=="event" || field.ends_with("_event"));
            ++depth;
        }else if(token=="}"){if(depth)--depth;}
        else if(definition && depth==1 && field=="id" && last=="="){
            auto [it,added]=events.emplace(token,work);
            if(!added && it->second!=work)it->second=SIZE_MAX;
        }
        field=std::move(last);
        last=std::move(token);
    }
}
void definitions() noexcept try {
    events.clear();
    std::unique_ptr<char*,decltype(api.release)> list(api.enumerate("events"),api.release);
    if(!list)return;
    std::map<std::string,size_t,std::less<>> origins;
    for(auto entry=list.get();*entry;++entry)try{
        std::string path="events/"+std::string(*entry);
        if(path.size()<4 || _stricmp(path.c_str()+path.size()-4,".txt") || strpbrk(*entry,"/\\:"))continue;
        auto root=api.origin(path.c_str());
        if(!root)continue;
        auto [it,added]=origins.try_emplace(root,0);
        auto& work=it->second;
        if(added)while(work<names.size() && !same(root,work))++work;
        if(work==names.size())continue;
        std::unique_ptr<File,decltype(api.close)> f(api.open(path.c_str()),api.close);
        if(!f)continue;
        auto n=api.length(f.get());
        if(n<=0)continue;
        std::string data(size_t(n),'\0');
        size_t pos=0;
        while(pos<data.size()){
            auto got=api.read(f.get(),data.data()+pos,data.size()-pos);
            if(got<=0)break;
            pos+=size_t(got);
        }
        if(pos==data.size())index(std::move(data),work);
        else failure(path,"short read of film event definitions");
    }catch(...){failure(*entry,"film event source unavailable");}
}catch(...){failure("events","film source enumeration failed");}
size_t owner(Ptr definition) noexcept {
    auto id=add(definition,0x20);
    auto n=at<uint64_t>(id,0x10),cap=at<uint64_t>(id,0x18);
    auto text=static_cast<const char*>(cap<16?id:at(id));
    if(!text || !n || n>cap)return SIZE_MAX;
    auto it=events.find(std::string_view(text,n));
    return it==events.end()?SIZE_MAX:it->second;
}
void setup(const std::vector<fs::path>& roots,const std::vector<std::string>& folders){
    names.clear();dirs.clear();f::directories.clear();
    for(auto& root:roots){
        auto prefix="mis/"+std::to_string(names.size())+"/";
        auto bytes=root.u8string();
        names.emplace_back(reinterpret_cast<const char*>(bytes.data()),bytes.size());
        for(auto& dir:folders)dirs.push_back(prefix+dir);
    }
    for(auto& dir:dirs)f::directories.push_back(dir);
}
}

uintptr_t base{};
DWORD tid{};
bool nested{},handler{},deliveryReady{};
Native active{};
Picture original{};
Native retired{};
uint64_t occurrence{},seq{},generation{};
struct Window {Native n; Picture saved; uint64_t token,worldId; std::string key; bool stale{};};
std::map<Ptr,Window> windows;

std::multimap<Ptr,Window> pending;
bool current_world(const Window& r) noexcept {
    if(!session::active() || r.worldId!=generation || !life::publishable(r.worldId))return false;
    return catalog::current_movie(r.n.game,r.worldId);
}
bool live_receipt(const Window& r) noexcept {return !r.stale && current_world(r);}
uint64_t receipt() noexcept{return occurrence;}
bool select_receipt(uint64_t token) noexcept {
    for(auto& [ptr,item]:windows)if(item.token==token && live_receipt(item)){
        active=item.n;original=item.saved;occurrence=token;return true;
    }
    return false;
}
Ptr world{},idler{};
float master{};
struct Entry {unsigned offset;uintptr_t target;Fn invoke;Fn original;};
#include "table.inc"
#include "subscription.inc"
bool why(unsigned line) noexcept{
    static unsigned last{};
    if(line!=last){char buf[64];snprintf(buf,sizeof buf,"film observation %u",line); diagnostic(buf);last=line;}
    return false;
}
using Query=const char*(*)(size_t,unsigned) noexcept;
Query names{},value{};
std::map<std::string,size_t,std::less<>> panelOwners;

struct ControlLookup {
    Ptr receiver{};
    size_t work=SIZE_MAX;
    explicit operator bool() const noexcept {return receiver && names;}
    const char* operator()(unsigned i) noexcept {
        if(!i){
            work=SIZE_MAX;
            auto str=add(receiver,0x58);
            auto len=at<size_t>(str,16),cap=at<size_t>(str,24);
            if(!len||cap<len)return nullptr;
            auto data=static_cast<const char*>(cap<16?str:at(str));
            if(!data)return nullptr;
            auto it=panelOwners.find(std::string_view(data,len));
            if(it!=panelOwners.end())work=it->second;
        }
        return work<catalog::controls.size() && catalog::controls[work].verified?names(work,i):nullptr;
    }
};

std::map<std::string,size_t,std::less<>> filmPanels;
Ptr resolve_picture(Ptr graphics,const char* name) noexcept;
#include "observe.inc"
#include "capture.inc"
bool intact() noexcept {
    if(!handler || tid!=GetCurrentThreadId())return false;
    for(auto& e:entries)if(*cell(e)!=reinterpret_cast<Slot>(e.invoke))return false;
    return true;
}
bool current() noexcept {
    Native n{};
    auto it=windows.find(active.window);
    return nested && occurrence && it!=windows.end() && it->second.token==occurrence &&
        live_receipt(it->second) && intact() && active.game==world && active.idler==idler &&
        observe_window(base,active.window,n) && recheck_picture(base,n,active.icon) && n==active;
}
Ptr resolve_picture(Ptr graphics,const char* name) noexcept {
    if(!name || !*name || !nested || !graphics)return nullptr;
    alignas(8) std::byte str[sizeof(Key)]{};
    engine.string_init(str,name);
    using Find=Ptr(*)(Ptr,Ptr);
    auto result=reinterpret_cast<Find>(base+0x4082a0)(add(graphics,0x410),str);
    engine.string_drop(str);
    return result;
}
Ptr lookup(const char* name) noexcept {return resolve_picture(active.graphics,name);}
bool check(uint64_t g,uint64_t o,const char* key,float& gain) noexcept {
    if(g!=generation || !select_receipt(o) || !current() || lookup(key)!=active.type)return false;
    gain=master;return true;
}
void remove_source() noexcept {
    if(handler)unsubscribe(true);
}
void settle() noexcept;
struct Scope {
    Scope(){nested=true;}
    ~Scope(){settle();active={};original={};occurrence=0;nested=false;}
};
void log(const char* action,const char* name) {
    char buf[300];
    LARGE_INTEGER q{},hz{};
    QueryPerformanceCounter(&q);QueryPerformanceFrequency(&hz);
    snprintf(buf,sizeof buf,"film %s key=%.128s W=%u E=%u serial=%llu time=%llu",action,name,active.windowNumber,active.eventNumber,occurrence,
        static_cast<unsigned long long>(q.QuadPart*1e6/hz.QuadPart));
    diagnostic(buf);
}
struct Page {
    Native n;
    uint64_t token,worldId;
    size_t work;
    struct Box { Ptr target{}; text::PageText text; };
    std::map<unsigned,Box> boxes;
    bool live=true;
};
std::map<Ptr,std::shared_ptr<Page>> pages;
bool box_current(const Page& page,unsigned i,Ptr target) noexcept {
    Native check{};
    ControlLookup control{page.n.window};
    if(!page.live || !nested || !intact() || !life::publishable(page.worldId) ||
       !catalog::current_movie(page.n.game,page.worldId) || !observe_window(base,page.n.window,check) ||
       check!=page.n || at(check.window)!=reinterpret_cast<Ptr>(base+0x2635110) ||
       !session::local_audience(check.country) || !control || !control(0) || control.work!=page.work)return false;
    return find_box(base,check.container,control(i))==target;
}
void textlog(const Page& page,const char* action,const char* name) {
    char buf[300];
    LARGE_INTEGER q{},hz{};
    QueryPerformanceCounter(&q);QueryPerformanceFrequency(&hz);
    snprintf(buf,sizeof buf,"control %s key=%.128s W=%u E=%u serial=%llu time=%llu",action,name,page.n.windowNumber,page.n.eventNumber,page.token,
        static_cast<unsigned long long>(q.QuadPart*1e6/hz.QuadPart));
    diagnostic(buf);
}
void release_page(Ptr w) noexcept {
    auto it=pages.find(w);
    if(it==pages.end())return;
    auto& page=*it->second;
    page.live=false;
    for(auto& [i,box]:page.boxes)box.text.retire(page.token);
    textlog(page,"retired","");
    pages.erase(it);
}
void release_boxes() noexcept {
    while(!pages.empty())release_page(pages.begin()->first);
}
void paint(const Native& n,uint64_t worldId){
    auto w=n.window;
    ControlLookup control{w};
    if(!worldId || !life::publishable(worldId) || !catalog::current_movie(n.game,worldId) ||
       !session::local_audience(n.country) || !control || !control(0)){
        release_page(w);return;
    }
    std::shared_ptr<Page> page;
    if(auto it=pages.find(w);it!=pages.end()){
        auto& old=*it->second;
        if(old.n!=n || old.worldId!=worldId || old.work!=control.work)release_page(w);
        else page=it->second;
    }

    std::vector<Ptr> slots;
    for(unsigned i=0;i<UINT_MAX;++i){
        auto name=control(i);
        if(!name)break;
        auto target=find_box(base,n.container,name);
        if(target && std::find(slots.begin(),slots.end(),target)!=slots.end())target=nullptr;
        slots.push_back(target);
    }
    if(page)std::erase_if(page->boxes,[&](auto& item){
        return item.first>=slots.size() || slots[item.first]!=item.second.target;
    });
    for(unsigned i=0;i<slots.size();++i){
        auto target=slots[i];
        if(!target)continue;
        if(!page){
            if(seq==UINT64_MAX){failure("control page","cannot begin, serial exhausted");return;}
            page=std::make_shared<Page>();
            page->n=n;page->token=++seq;page->worldId=worldId;
            page->work=control.work;
            pages.emplace(w,page);
            textlog(*page,"begin",names(page->work,i));
        }
        if(!page->live)return;
        if(!box_current(*page,i,target))continue;

        auto [it,fresh]=page->boxes.try_emplace(i);
        auto& box=it->second;
        if(fresh){
            box.target=target;
            if(!box.text.begin(page->token)){page->boxes.erase(it);continue;}
        }
        const std::array<Ptr,1> single{target};
        if(!box.text.update(page->token,single,[&](unsigned){return value(page->work,i);},
          [&](unsigned,const char* data){
            if(!box_current(*page,i,target))return false;
            struct alignas(16) View { const char* text; uint32_t length; uint8_t flag; };
            View v{data,static_cast<unsigned>(strlen(data)),0};
            reinterpret_cast<void(*)(Ptr,View*)>(base+0x1dd50e0)(target,&v);
            if(!box_current(*page,i,target)||!equals(add(add(target,0x158),offsetof(Key,bytes)),data))return false;
            textlog(*page,"readback",names(page->work,i));
            return true;
        }))textlog(*page,"write refused or stale","");
    }
}

bool same_receiver(const Native& n,Ptr w) noexcept {
    return n.window==w && n.windowNumber==at<uint32_t>(w,0x98) &&
           n.eventNumber==at<uint32_t>(w,0xa1c) && n.idler==at(w,0xa8) &&
           n.container==at(w,0x78) && n.handle==at(w,0xb0);
}

bool drop_stream(const Window& r) noexcept {
    if(!f::leaving(r.worldId,r.token))return false;
    auto it=picture462::bindings.find(r.token);
    if(it!=picture462::bindings.end() && it->second.binding.wrapper && !it->second.input &&
       !media::withdraw_film(r.key))return false;
    return true;
}
bool discard(decltype(windows)::iterator it) noexcept {
    auto& r=it->second;
    r.stale=true;
    if(!drop_stream(r))return false;
    if(picture462::finish(r.token))windows.erase(it);
    else {
        pending.insert(windows.extract(it));
        diagnostic("film grant isolated");
    }
    return true;
}

void settle() noexcept {
    for(auto it=windows.begin();it!=windows.end();){
        auto next=it++;
        if(next->second.stale && !discard(next))diagnostic("film retirement pending");
    }
}
void retry_surfaces() noexcept {
    for(auto it=pending.begin();it!=pending.end();){
        auto old=it++;
        if(picture462::finish(old->second.token))pending.erase(old);
    }
}
void clear_receipts() noexcept {
    retry_surfaces();

    pending.clear();
    for(auto& [ptr,item]:windows)picture462::finish(item.token);
    windows.clear();
    retired={};active={};original={};occurrence=0;
}
void update(Ptr w) {
    if(!deliveryReady || nested || !intact())return;
    Scope guard;
    auto stale=[&]{
        auto old=windows.find(w);
        if(old!=windows.end())old->second.stale=true;
    };
    Native n{};
    if(!observe_window(base,w,n)){release_page(w);stale();return;}
    if(!session::active()){
        release_boxes();
        if(!windows.empty() && f::drain())clear_receipts();
        return;
    }
    const auto id=life::current();
    if(!id || !catalog::current_movie(n.game,id) || !life::publishable(id)){release_page(w);stale();return;}
    if(at(w)==reinterpret_cast<Ptr>(base+0x2635110) && names){
        try{paint(n,id);}catch(...){diagnostic("control update failure");}

        Native check{};
        if(!intact() || !session::active() || !observe_window(base,w,check) || check!=n || !catalog::current_movie(n.game,id) || !life::publishable(id)){release_page(w);stale();return;}
    }else release_page(w);
    if(f::blocked){
        if(f::drain()){clear_receipts();world=idler=nullptr;}
        return;
    }
    retry_surfaces();
    if(!f::match || !GetModuleHandleW(L"d3d11.dll")){stale();return;}
    auto work=films::owner(n.definition);
    std::string skipped;
    auto name=choose_picture(base,n,work,skipped);
    if(!name){stale();return;}
    auto previous=windows.find(w);
    if(previous!=windows.end() && (!live_receipt(previous->second) || previous->second.n!=n) &&
       !discard(previous))return;
    auto it=windows.find(w);
    if(it!=windows.end()){if(!select_receipt(it->second.token))return;}
    else {
        occurrence=0;
        if(world && (world!=n.game||idler!=n.idler))return;
        generation=id;world=n.game;idler=n.idler;
        if(n==retired)return;
        active=n;
        if(seq==UINT64_MAX){failure(name,"film serial exhausted");return;}
        if(!capture(active,original)){failure(name,"film capture failed, original texture unavailable");return;}
        occurrence=++seq;

        for(auto& [other,item]:windows)
            if(item.worldId==generation && item.n.type==n.type){original=item.saved;break;}
        windows.emplace(w,Window{active,original,occurrence,generation,name});
        log("begin",name);
        if(!skipped.empty())failure(name,("using first matching icon, ignoring "+skipped).c_str());
    }
    if(n!=active)return;
    if(!f::filled(generation,occurrence,name,work) && !f::blocked){occurrence=0;active={};}
}
uintptr_t tick(void*w,uintptr_t a,uintptr_t b,uintptr_t c){
    try{update(w);}catch(...){diagnostic("film update failure");}
    return entries[at(w)==reinterpret_cast<Ptr>(base+0x2635110)?3:0].original(w,a,b,c);
}

Ptr replacement{};
bool owned(const Window& r) noexcept {
    auto image=reinterpret_cast<Ptr>(base);
    if(!intact() || !r.token || !r.worldId || generation!=r.worldId ||
       world!=r.n.game || idler!=r.n.idler || at(image,0x335a3d8)!=idler)return false;
    auto game=at(image,0x3359b98);
    if(game==world){
        if(!current_world(r))return false;
    }else if(!r.stale || !replacement || game!=replacement ||
             !session::active() || !life::publishable(r.worldId))return false;
    auto app=at(idler,0xe8);
    if(!app || !r.n.graphics || at(app,0x58)!=r.n.graphics)return false;
    alignas(8) std::byte str[sizeof(Key)]{};
    engine.string_init(str,r.key.c_str());
    using Find=Ptr(*)(Ptr,Ptr);
    auto type=reinterpret_cast<Find>(base+0x4082a0)(add(r.n.graphics,0x410),str);
    engine.string_drop(str);
    return type && type==r.n.type;
}
bool release_target(const picture462::Identity& grant,Picture& p) noexcept {
    auto it=windows.find(grant.n.window);
    auto matches=[&](const Window& r){
        return grant.world==r.worldId && grant.receipt==r.token && grant.n==r.n &&
               owned(r) && capture(r.n,p);
    };
    if(it!=windows.end() && it->second.token==grant.receipt)return matches(it->second);
    auto [first,last]=pending.equal_range(grant.n.window);
    for(;first!=last;++first)if(matches(first->second))return true;
    return false;
}
void retire(int edge,void* w) noexcept {
    auto page=pages.find(w);
    if(page!=pages.end() && at<uint32_t>(w,0x98)==page->second->n.windowNumber &&
       at<uint32_t>(w,0xa1c)==page->second->n.eventNumber)release_page(w);
    auto it=windows.find(w);
    if(it==windows.end())return;
    auto& r=it->second;
    const bool closing=live_receipt(r) && same_receiver(r.n,w);
    r.stale=true;
    if(closing)retired=r.n;
    diagnostic(!closing?"film stale receiver":edge==1?"film option":"film hide");
    if(nested)return;
    Scope guard;
}
uintptr_t close_edge(int i,void*w,uintptr_t a,uintptr_t b,uintptr_t c){
    auto forward=entries[i+(at(w)==reinterpret_cast<Ptr>(base+0x2635110)?3:0)].original;
    if(GetCurrentThreadId()==tid)retire(i,w);
    return forward(w,a,b,c);
}
uintptr_t option(void*w,uintptr_t a,uintptr_t b,uintptr_t c){return close_edge(1,w,a,b,c);}
uintptr_t hide(void*w,uintptr_t a,uintptr_t b,uintptr_t c){return close_edge(2,w,a,b,c);}
}
namespace mis::picture462::engine {
bool acquire(Identity& id,Picture& p,bool publishing) noexcept {
    using namespace film462;
    if(!publishing && withdrawing){
        id=*withdrawing;
        return release_target(id,p);
    }
    if(!film462::current() || (publishing && lookup(media::film::key.data())!=active.type))return false;
    id.n=active;id.world=generation;id.receipt=occurrence;
    return capture(active,p);
}
}
namespace mis::film462 {
bool owned_export(HMODULE,const char*);
bool resource_name(HMODULE image,const char* symbol,std::string& out){
 if(!owned_export(image,symbol))return failure(symbol,"resource export missing or owned by another module");
 using Name=const char*(*)() noexcept;
 const char* text=reinterpret_cast<Name>(GetProcAddress(image,symbol))();
 if(!text||!*text)return failure(symbol,"empty resource name");
 std::string path(text);
 if(path.find_first_of(":\\")!=std::string::npos||path.find("//")!=std::string::npos)return failure(symbol,"unsafe resource separator or drive");
 auto name=std::filesystem::u8path(path);
 if(name.has_root_path())return failure(symbol,"rooted resource path");
 for(auto& part:name)if(part.empty()||part=="."||part=="..")return failure(symbol,"empty or relative dot segment");
 out=std::move(path);
 return true;
}
#include "boxes.inc"

void index_panels() noexcept {
    namespace fs=std::filesystem;
    filmPanels.clear();
    auto& roots=session_input::film_roots;
    for(size_t i=0;i<roots.size();++i)try{
        auto dir=roots[i]/"interface";
        if(!session_input::regular(dir,true))continue;
        decltype(filmPanels) pending;
        for(auto& entry:fs::directory_iterator(dir)){
            auto path=entry.path();
            if(_wcsicmp(path.extension().c_str(),L".gui") || !session_input::regular(path))continue;
            auto key=path.lexically_relative(roots[i]).generic_u8string();
            auto k=reinterpret_cast<const char*>(key.c_str());
            auto origin=api.origin(k);
            if(!origin || api.link(k) || !fs::equivalent(roots[i],fs::u8path(origin)))continue;
            std::ifstream gui(path,std::ios::binary);
            if(!gui){failure(path_text(path),"cannot read film panel names");continue;}
            panels(gui,i,pending);
        }
        filmPanels.merge(pending);
        for(auto& item:pending)filmPanels.at(item.first)=SIZE_MAX;
    }catch(...){diagnostic("Cannot read film work GUI directory");}
}

bool ensure_windows() noexcept {
    if(handler ? intact() : subscribe(true))return true;
    return failure("delivery windows","subscription failed, check thread, slot ownership and write access");
}
}
namespace mis::media::film {
bool verified_connect() noexcept {
    using namespace film462;
    try{
        if(!catalog::active){diagnostic("film isolated inputs rejected");return false;}
        diagnostic("enabled media declarations");

        auto image=GetModuleHandleW(nullptr);
        if(!image||!api.resolve(image)){diagnostic("film mounted reader unavailable");return false;}
        base=reinterpret_cast<uintptr_t>(image);tid=GetCurrentThreadId();
        for(auto& e:entries)if(*cell(e)!=reinterpret_cast<Slot>(base+e.target))return failure("film preparation","unexpected window slot target");
        const bool barrier=entries[1].invoke==option && entries[2].invoke==hide && cell(entries[1])!=cell(entries[2]);
        const bool render=GetThreadId(GetCurrentThread())==tid && GetThreadDesktop(tid)!=nullptr && entries[0].invoke==tick;

        return connect({films::enumerate,api.release,films::directory,films::open,films::length,films::read,films::close,films::accept,{},films::lease,films::movie,films::origin},
            picture462::provider(barrier,render),film462::check,Inventory::scan) || failure("film preparation","media provider or lifecycle connection refused");
    }catch(...){return failure("film preparation","exception connecting media provider");}
}
bool attach() noexcept {
    if(!deliver || !match)
        return film462::failure("film subscription","missing playback callback");
    if(!film462::ensure_windows())return false;
    diagnostic("film subscribed");return true;
}
}

namespace mis::media::film {

}

namespace catalog {
namespace m=mis::media::film;
namespace win=mis::film462;
bool start_movie(uint64_t id) noexcept {
 if(m::blocked && m::drain()){
  win::clear_receipts();
  win::world=win::idler=nullptr;
 }
 win::films::definitions();
 win::index_panels();
 return m::prepare_world(id) || win::failure("film world","resource preparation refused");
}
bool stop_movie(uint64_t id) noexcept {
 if(!id || (win::world && id!=win::generation))return false;
 for(auto& [ptr,item]:win::windows)item.stale=true;
 if(win::world && session::active())
  win::replacement=win::at(reinterpret_cast<win::Ptr>(win::base),0x3359b98);
 struct Reset {~Reset(){win::replacement=nullptr;}} reset;

 if(!m::before_loss(id)){
  win::pending.clear();
  return false;
 }
 win::clear_receipts();
 win::world=win::idler=nullptr;
 return true;
}
void revoke_movie() noexcept {win::remove_source();}
}

#include "worker.inc"

namespace mis::film462 {
HMODULE playback{},page_module{};
PageInputs page;
struct FilmInputs {
 std::vector<std::filesystem::path> roots;
 std::vector<std::string> paths;
 std::string stream,suffix;
 float volume{};
};
FilmInputs film;
struct Binding {
 const Package* package;
 planet_start::Publisher* slot;
 bool valid;
};
std::vector<Binding> bindings;
bool owned_export(HMODULE h,const char* name){
 auto address=GetProcAddress(h,name);
 HMODULE owner{};
 return address && GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|
    GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,reinterpret_cast<LPCWSTR>(address),&owner)&&owner==h;
}
float parse_volume(std::istream& input,const char*& reason){
    auto trim=[](std::string_view s){
        constexpr auto spaces=" \t\r\n\v\f";
        auto first=s.find_first_not_of(spaces);
        if(first==s.npos)return std::string_view{};
        return s.substr(first,s.find_last_not_of(spaces)-first+1);
    };
    reason="master_volume missing, film muted";
    float gain=0;
    std::string line;
    while(std::getline(input,line)){
        auto row=trim(std::string_view(line).substr(0,line.find('#')));
        auto eq=row.find('=');
        if(trim(row.substr(0,eq))!="master_volume")continue;
        auto value=eq==row.npos?std::string_view{}:trim(row.substr(eq+1));
        if(value.empty()){reason="master_volume empty, film muted";return 0;}
        float volume{};
        auto end=value.data()+value.size();
        auto r=std::from_chars(value.data(),end,volume);
        if(r.ec!=std::errc{}||r.ptr!=end){reason="invalid master_volume number, film muted";return 0;}
        if(!(volume>=0 && volume<=100)){reason="master_volume outside 0-100, film muted";return 0;}
        gain=volume/100.0f;
        reason=nullptr;
    }
    if(input.bad()||!input.eof()){reason="volume read failed, film muted";return 0;}
    return gain;
}
float film_volume() noexcept try {
    std::ifstream prefs(catalog::user/"settings.txt");
    const char* reason=nullptr;
    auto gain=parse_volume(prefs,reason);
    if(reason)failure("settings.txt",reason);
    return gain;
}catch(...){failure("settings.txt","volume read exception, film muted");return 0;}

bool film_inputs(const Inputs& in,const Package& p){
 if(playback)return failure(p.capability,"second film provider");
 if(!p.declarations.empty())return failure(p.capability,"film provider declares words");
 for(auto name:{"mis_film_match","mis_film_reader","mis_film_frame"})
    if(!owned_export(p.image,name))return failure(name,"film export missing or owned by another module");
 std::string directory,stream,suffix;
 if(!resource_name(p.image,"mis_film_catalog_path",directory)||
    !resource_name(p.image,"mis_film_stream_path",stream)||
    !resource_name(p.image,"mis_film_extension",suffix))return false;
 if(!suffix.starts_with('.')||suffix.find('/')!=std::string::npos)return failure(p.capability,"invalid film extension");
 if(directory==stream)return failure(p.capability,"film catalog and stream paths coincide");
 auto roots=in.requests.at(p.capability);
 if(roots.empty())return failure(p.capability,"no requested film roots");
 film={std::move(roots),{directory,stream},std::move(stream),std::move(suffix),film_volume()};
 films::setup(film.roots,film.paths);
 playback=p.image;
 return true;
}
bool inputs_for(const Inputs& in,const Package& p) try {
 if(GetProcAddress(p.image,"control_name")||GetProcAddress(p.image,"control_value")||
    GetProcAddress(p.image,"control_load")||GetProcAddress(p.image,"control_resource")){
  PageInputs candidate;
  if(page_module)return failure(p.capability,"second control provider");
  if(!owned_export(p.image,"control_name")||!owned_export(p.image,"control_value"))
      return failure(p.capability,"missing or foreign control name/value export");
  if(!page_inputs(in,p,candidate))return failure(p.capability,"control declarations or service inputs unavailable");
  page=std::move(candidate);
  page_module=p.image;
  return true;
 }
 if(GetProcAddress(p.image,"mis_film_frame")||GetProcAddress(p.image,"mis_film_reader")||
    GetProcAddress(p.image,"mis_film_match"))return film_inputs(in,p);
 return true;
}catch(...){return failure(p.capability,"exception reading delivery inputs");}
bool prepare_delivery(const Inputs& in) noexcept try{
 catalog::user=in.user;

 catalog::scripts.reserve(in.packages.size());
 for(auto& p:in.packages){
  auto slot=p.declarations.empty()?nullptr:&catalog::scripts.emplace_back();
  bindings.push_back({&p,slot,inputs_for(in,p)});
 }
 catalog::active=true;

 const bool movieReady=playback && media::film::verified_connect();
 const bool pageReady=page_module && (movieReady || prepare_boxes());
 for(auto& b:bindings){
  auto& p=*b.package;
  if(playback && p.image==playback && !movieReady)
      b.valid=failure(p.capability,"film preparation failed, skipping provider");
  if(page_module && p.image==page_module && !pageReady)
      b.valid=failure(p.capability,"control preparation failed, mounted reader unavailable");
 }
 return true;
}catch(...){return failure("delivery preparation","exception building shared publisher slots");}
bool committed(HMODULE h,life::Entry entry) noexcept {
 for(auto& b:bindings){
  auto& p=*b.package;
  if(p.image!=h)continue;
  if(!b.valid)return failure(p.capability,"binding skipped after input or preparation failure");
  if(p.entry!=entry)return failure(p.capability,"binding entry changed");

  if(h==page_module){
   if(!bind_boxes(h,entry,page))return failure(p.capability,"control binding refused exports or declarations");
   if(!ensure_windows()){
    names=value=nullptr;
    catalog::controls.swap(page.controls);
    catalog::auxiliaries.swap(page.auxiliaries);
    return failure(p.capability,"control window subscription failed");
   }
  }
  if(h==playback){
   f::work_name=films::name;
   if(!media::film::bind_plugin(h)||!media::film::attach()){
    media::film::deliver=nullptr;
    media::film::match=nullptr;
    return failure(p.capability,"film binding or window subscription failed");
   }
   master=film.volume;
   session_input::paths.swap(film.paths);
   session_input::stream.swap(film.stream);
   session_input::suffix.swap(film.suffix);
   session_input::film_roots.swap(film.roots);
   catalog::movie=true;
  }
  if(b.slot)*b.slot={p.path.c_str()+p.path.native().find_last_of(L"\\/")+1,p.declarations};
  return true;
 }
 return failure("delivery binding","module absent from prepared packages");
}
bool subscribe_delivery() noexcept {
 deliveryReady=catalog::movie || names;
 return true;
}
}
extern "C" __declspec(dllexport) bool mis_supply(const mis::Engine& verified,mis::Sources& result) noexcept try {
 using namespace mis;
 if(catalog::active)return film462::failure("platform supply","catalog already active");
 if(!session::install(reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr))))
    return film462::failure("platform supply","session installation failed");
 engine=verified;
 result={planet_start::verified_sources,language::api,language::record,language::forget,language::invoke,
         film462::prepare_delivery,film462::subscribe_delivery,film462::committed};
 return true;
}catch(...){return mis::film462::failure("platform supply","exception installing session or sources");}
