// SPDX-License-Identifier: MPL-2.0
// Included only by selection.cpp. No engine calls until a successful init.
#include <atomic>
#include <mutex>
#include <array>
#include <stdexcept>

namespace mis::anchor {
namespace fs=std::filesystem;
using namespace std::string_literals;
static fs::path tree;
static std::string mountName;
static constexpr char entry[]="mis/main.lua";
static std::string scriptRoot;
static std::vector<HMODULE> images;
static std::atomic<bool> waiting{}, published{};
static unsigned generation;
static bool installed;
static std::mutex boundary;
static std::string line;
static constexpr char key[]="common/mis/anchor.txt";

static int (*init)(const char*);
static int (*mount)(const char*,const char*,int);
static char** (*search)();
static void (*release)(void*);
static const char* (*origin)(const char*);
static void* (*open)(const char*);
static long long (*length)(void*);
static long long (*read)(void*,void*,unsigned long long);
static int (*close)(void*);
using Visit=int(*)(void*,const char*,const char*,int);
static int (*enumerate)(const char*,Visit,void*);

static void note(const std::string& s){
    diagnostic(("anchor "+std::to_string(GetTickCount64())+" "+s).c_str());
}
static std::string hash(std::string_view bytes){
    BCRYPT_ALG_HANDLE h{};
    unsigned char out[32];
    if(BCryptOpenAlgorithmProvider(&h,BCRYPT_SHA256_ALGORITHM,nullptr,0))throw std::runtime_error("Anchor cannot initialize SHA-256 because BCryptOpenAlgorithmProvider failed.");
    auto result=BCryptHash(h,nullptr,0,(PUCHAR)bytes.data(),static_cast<ULONG>(bytes.size()),out,sizeof out);
    BCryptCloseAlgorithmProvider(h,0);
    if(result||bytes.size()>ULONG_MAX)throw std::runtime_error("Anchor cannot compute SHA-256 because BCryptHash failed or the input exceeds ULONG_MAX.");
    std::string hex;
    constexpr char digits[]="0123456789abcdef";
    for(auto b:out){hex+=digits[b>>4];hex+=digits[b&15];}
    return hex;
}
static std::string binary(HMODULE image){
    fs::path path;
    try{path=session_input::module_path(image);}
    catch(const std::system_error& e){
        throw std::runtime_error("Anchor cannot resolve module handle "+std::to_string(reinterpret_cast<uintptr_t>(image))+
                                 " with GetModuleFileNameW (Windows error "+std::to_string(e.code().value())+").");
    }
    std::ifstream in(path,std::ios::binary);
    std::string bytes(std::istreambuf_iterator<char>(in),{});
    if(in.bad()||bytes.empty()||fs::file_size(path)!=bytes.size())throw std::runtime_error("Anchor cannot read module "+session_input::utf8(path)+" completely because the file is inaccessible, empty or differs in size from the bytes read.");
    auto digest=hash(bytes);
    note("image "+fs::path(path).filename().string()+" "+std::to_string(bytes.size())+" "+digest);
    return digest;
}
static void verify_sources(){
    auto dir=origin(key);
    if(!dir || !fs::equivalent(tree,fs::u8path(dir)))
        throw std::runtime_error("Anchor verification failed because common/mis/anchor.txt is missing or shadowed by another mount.");
    auto root=origin(entry);
    if(scriptRoot!=(root?root:""))throw std::runtime_error("Anchor verification failed because the source of mis/main.lua changed.");
}
static void publish(){
    // Fixed-width component digests. File names, installation paths and discovery
    // order never enter the digest. Keep multiplicity and distinguish roles.
    std::string material="core "+binary(images.front())+"\n";
    std::vector<std::string> plugins;
    for(size_t i=1;i<images.size();++i)plugins.push_back(binary(images[i]));
    std::sort(plugins.begin(),plugins.end());
    for(auto& v:plugins)material+="native "+v+"\n";

    // The current simulation VM has one virtual entry. Use its actual winner,
    // not a filesystem walk of every mounted presentation asset.
    if(auto root=origin(entry)){
        scriptRoot=root;
        std::unique_ptr<void,decltype(close)> file(open(entry),close);
        if(!file)throw std::runtime_error("Anchor cannot open mis/main.lua because PhysFS returned no file handle.");
        auto n=length(file.get());
        if(n<0||n>ULONG_MAX)throw std::runtime_error("Anchor cannot hash mis/main.lua because PhysFS returned a negative length or a size above ULONG_MAX.");
        std::string bytes(static_cast<size_t>(n),'\0');
        if(read(file.get(),bytes.data(),bytes.size())!=n)throw std::runtime_error("Anchor cannot hash mis/main.lua because PhysFS did not return the expected number of bytes.");
        auto digest=hash(bytes);
        note("script "+scriptRoot+"/"+entry+" "+std::to_string(n)+" "+digest);
        material+="simulation "+digest+"\n";
    }
    line="# "+hash(material)+"\n";
    auto temp=tree/"anchor.tmp";
    std::ofstream out(temp,std::ios::binary|std::ios::trunc);
    out.write(line.data(),line.size());
    out.close();
    if(!out)throw std::runtime_error("Anchor cannot publish "+session_input::utf8(temp)+" because writing or closing the temporary file failed.");
    fs::rename(temp,tree/key);
    verify_sources();
    note("written bytes="+std::to_string(line.size())+" "+line.substr(0,line.size()-1));
    published=true;
}

// Wait for the engine to consume common data after init, even when no
// unpacked mod declares MIS. Only PhysFS can resolve the winning script.
static bool common_path(const char* path){
    if(!path)return false;
    while(*path=='/')++path;
    return !_strnicmp(path,"common",6)&&(!path[6]||path[6]=='/');
}
// PhysFS can call from a worker. Close the shared gate there, never
// tear down owner-thread providers or register words from that thread.
static void fail(const char* reason) noexcept {
    services::close_admission();
    waiting=false;
    diagnostic("MIS disabled: anchor failed");
    diagnostic(reason);
}
bool accept() noexcept {
    std::lock_guard lock(boundary);
    if(services::closed())return false;
    if(!published)fail("anchor unavailable at template registration");
    else try{verify_sources();}
    catch(const std::exception& e){fail(e.what());return false;}
    catch(...){fail("anchor verification failed");return false;}
    return published;
}
// Run synchronously before the engine can enumerate the new common subtree.
static void ready(const char* where,const char* name) noexcept {
    if(!waiting||!common_path(name))return;
    std::lock_guard lock(boundary);
    if(!waiting||services::closed())return;
    try{
        std::unique_ptr<char*,decltype(release)> list(search(),release);
        if(!list)throw std::runtime_error("Anchor cannot inspect mounted sources because PhysFS returned no search path.");
        for(auto p=list.get();*p;++p)note("search "+std::string(*p));
        waiting=false;
        note("before "s+where+" "+(name?name:""));
        publish();
    }catch(const std::exception& e){fail(e.what());}
    catch(...){fail("anchor publication failed");}
}
static int onEnum(const char* dir,Visit visit,void* ctx){
    ready("enumerate",dir);
    return enumerate(dir,visit,ctx);
}
static void* onOpen(const char* name){
    ready("open",name);
    auto file=open(name);
    if(published&&name&&std::strcmp(name,key)==0)
        note("game open "+std::string(name)+(file?" ok":" failed"));
    return file;
}
static long long onRead(void* file,void* data,unsigned long long size){
    auto n=read(file,data,size);
    if(published&&n==static_cast<long long>(line.size())&&!memcmp(data,line.data(),line.size()))
        note("game read exact bytes="+std::to_string(n));
    return n;
}
static int onInit(const char* argv){
    auto ok=init(argv);
    if(!installed||services::closed())return ok;
    try{
        if(!ok)throw std::runtime_error("Anchor cannot initialize because PHYSFS_init returned failure.");
        if(!mount(mountName.c_str(),nullptr,1))throw std::runtime_error("Anchor cannot mount "+mountName+" because PHYSFS_mount returned failure.");
        note("init="+std::to_string(++generation)+" success mount=1 "+mountName);
        waiting=generation>=2&&!images.empty()&&!published;
    }catch(const std::exception& e){fail(e.what());}
    catch(...){fail("anchor initialization failed");}
    return ok;
}
template<class T> static T lookup(const char* name){
    return reinterpret_cast<T>(GetProcAddress(GetModuleHandleW(nullptr),name));
}
// The copied prefixes consist exclusively of complete position-independent
// instructions. Never guess the length on an unknown executable.
template<class T,size_t N>
static bool observe(T& fn,T callback,const unsigned char (&prefix)[N]){
    auto entry=reinterpret_cast<unsigned char*>(fn);
    if(!entry||memcmp(entry,prefix,N))return false;
    auto base=reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    unsigned char* page=nullptr;
    for(uintptr_t p=base-0x10000;p>base-0x70000000&&!page;p-=0x10000)
        page=static_cast<unsigned char*>(VirtualAlloc(reinterpret_cast<void*>(p),4096,
                MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE));
    if(!page)return false;
    auto jump=[](unsigned char* at,uintptr_t target){
        at[0]=0x48;at[1]=0xb8;memcpy(at+2,&target,8);at[10]=0xff;at[11]=0xe0;
    };
    jump(page,reinterpret_cast<uintptr_t>(callback));
    memcpy(page+16,entry,N);
    jump(page+16+N,reinterpret_cast<uintptr_t>(entry+N));
    auto distance=reinterpret_cast<intptr_t>(page)-reinterpret_cast<intptr_t>(entry+5);
    DWORD old,unused;
    if(distance<INT32_MIN||distance>INT32_MAX||!VirtualProtect(page,4096,PAGE_EXECUTE_READ,&old)||
       !VirtualProtect(entry,5,PAGE_EXECUTE_READWRITE,&old)){
        VirtualFree(page,0,MEM_RELEASE);return false;
    }
    fn=reinterpret_cast<T>(page+16);
    auto relative=static_cast<int32_t>(distance);
    entry[0]=0xe9;memcpy(entry+1,&relative,4);
    VirtualProtect(entry,5,old,&unused);
    FlushInstructionCache(GetCurrentProcess(),page,64);
    FlushInstructionCache(GetCurrentProcess(),entry,5);
    return true;
}
static bool install(const fs::path& dir) noexcept try{
    tree=dir/"anchor";
    fs::create_directories((tree/key).parent_path());
    fs::remove(tree/key);
    auto name=tree.generic_u8string();
    mountName.assign(name.begin(),name.end());
    init=lookup<decltype(init)>("?PHYSFS_init@@YAHPEBD@Z");
    mount=lookup<decltype(mount)>("?PHYSFS_mount@@YAHPEBD0H@Z");
    search=lookup<decltype(search)>("?PHYSFS_getSearchPath@@YAPEAPEADXZ");
    release=lookup<decltype(release)>("?PHYSFS_freeList@@YAXPEAX@Z");
    origin=lookup<decltype(origin)>("?PHYSFS_getRealDir@@YAPEBDPEBD@Z");
    open=lookup<decltype(open)>("?PHYSFS_openRead@@YAPEAUPHYSFS_File@@PEBD@Z");
    read=lookup<decltype(read)>("?PHYSFS_readBytes@@YA_JPEAUPHYSFS_File@@PEAX_K@Z");
    length=lookup<decltype(length)>("?PHYSFS_fileLength@@YA_JPEAUPHYSFS_File@@@Z");
    close=lookup<decltype(close)>("?PHYSFS_close@@YAHPEAUPHYSFS_File@@@Z");
    enumerate=lookup<decltype(enumerate)>("?PHYSFS_enumerate@@YAHPEBDP6A?AW4PHYSFS_EnumerateCallbackResult@@PEAX00W4PHYSFS_FileType@@@Z1@Z");
    if(!init||!mount||!search||!release||!origin||!open||!read||!length||!close||!enumerate){
        note("MIS disabled: missing PhysFS export");return false;
    }
    if(!observe(init,onInit,{0x48,0x89,0x5c,0x24,8})){
        note("MIS disabled: PHYSFS_init unexpected prologue or unavailable");return false;
    }
    if(!observe(enumerate,onEnum,{0x4c,0x89,0x44,0x24,0x18}))throw std::runtime_error("Anchor cannot observe PHYSFS_enumerate because the entry prefix differs or the hook could not be installed.");
    if(!observe(open,onOpen,{0x40,0x55,0x56,0x57,0x41,0x54}))throw std::runtime_error("Anchor cannot observe PHYSFS_openRead because the entry prefix differs or the hook could not be installed.");
    if(!observe(read,onRead,{0x40,0x53,0x56,0x41,0x56}))throw std::runtime_error("Anchor cannot observe PHYSFS_readBytes because the entry prefix differs or the hook could not be installed.");
    note("installed; MIS pending mounts");
    installed=true;
    return true;
}catch(const std::exception& e){note("MIS disabled: "s+e.what());return false;}
catch(...){diagnostic("anchor MIS disabled: installation failed");return false;}
void loaded(HMODULE h){
    if(images.empty()){
        HMODULE self{};
        if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
           reinterpret_cast<LPCWSTR>(&loaded),&self))throw std::runtime_error("Anchor cannot identify the core module because GetModuleHandleExW failed (Windows error "+std::to_string(GetLastError())+").");
        images.push_back(self);
    }
    images.push_back(h);
}
} // namespace mis::anchor
