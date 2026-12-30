// SPDX-License-Identifier: MPL-2.0
#define NOMINMAX
#include "player.h"
#include "timeline.h"
#include <windows.h>
#include <wincodec.h>
#include <cstring>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <wrl/client.h>
#include <thread>
#include <chrono>
#include <mutex>
#include <atomic>
#include <vector>
#include <string>
#include <memory>
#include <algorithm>
#pragma comment(lib,"ole32.lib")
#pragma comment(lib,"uuid.lib")
#pragma comment(lib,"windowscodecs.lib")
namespace media39 {
using Microsoft::WRL::ComPtr;
using U=std::uint64_t;
static float level(float g){return g>=0 && g<=1 ? g : 0;}
struct Handle { HANDLE h; ~Handle(){if(h && h!=INVALID_HANDLE_VALUE) CloseHandle(h);} };
struct Timer {
    Handle t{CreateWaitableTimerExW(nullptr,nullptr,2,TIMER_ALL_ACCESS)};
    void pause(){
        LARGE_INTEGER due{};due.QuadPart=-20000;
        if(t.h && SetWaitableTimer(t.h,&due,0,nullptr,nullptr,FALSE))
            WaitForSingleObject(t.h,20);
        else Sleep(2);
    }
};
struct Player {
    Range file{};
    std::string path;
    const char* parseError="invalid MJF header, timeline or payload size";
    void problem(const char* reason) const noexcept {
        report("{} {}x{}: {}",path,width,height,reason);
    }
    ~Player(){if(file.release)file.release(file.context);}
    Timeline timeline;
    std::vector<std::pair<U,DWORD>> index;
    DWORD width{},height{},stride{};
    U samples{},offset{};
    std::atomic<bool> shown{false};
    Bytes jpeg;
    bool read(U at,void* dst,DWORD n) const noexcept {
        return at<=file.size && n<=file.size-at && file.read(file.context,at,dst,n);
    }
    bool parse(){
        DWORD header[4]{};
        if(!read(0,header,16))return false;
        bool v2=!memcmp(header,"MJF2",4);
        if(!v2 && memcmp(header,"MJF1",4))return false;
        width=header[1];height=header[2];
        U n=header[3];
        // CopyPixels takes UINT for both row pitch and total byte count.
        if(!width || !height || U(width)*height>UINT_MAX/4){
            parseError="RGBA dimensions cannot be represented by WIC CopyPixels";
            return false;
        }
        if(!n || n>file.size/(v2?12:6404))return false;
        stride=width*height*4;
        offset=16;
        for(U i=0;i<=n;i++){
            U tick=i*1600;
            if(v2){
                if(!read(offset,&tick,8))return false;
                offset+=8;
                if(i ? tick<=timeline.ticks.back() : tick!=0)return false;
            }
            timeline.ticks.push_back(tick);
        }
        samples=timeline.duration();
        U table=offset;
        if(v2)offset+=4*n;
        if(offset>file.size || samples>(file.size-offset)/4)return false;
        U end=file.size-samples*4;
        for(U i=0;i<n;i++){
            DWORD size{};
            if(!read(v2?table+4*i:offset,&size,4))return false;
            if(!v2)offset+=4;
            if(offset>end || size>end-offset)return false;
            index.emplace_back(offset,size);
            offset+=size;
        }
        return end==offset;
    }
    bool decode(IWICImagingFactory* factory,U frame,Bytes& dst) try {
        auto [at,size]=index[frame%index.size()];
        jpeg.resize(size);
        if(!read(at,jpeg.data(),size))return false;
        ComPtr<IWICStream> stream;
        ComPtr<IWICBitmapDecoder> decoder;
        ComPtr<IWICBitmapFrameDecode> image;
        ComPtr<IWICFormatConverter> convert;
        UINT w=0,h=0;
        if(!(SUCCEEDED(factory->CreateStream(&stream)) &&
            SUCCEEDED(stream->InitializeFromMemory(jpeg.data(),size)) &&
            SUCCEEDED(CoCreateInstance(CLSID_WICJpegDecoder,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&decoder))) &&
            SUCCEEDED(decoder->Initialize(stream.Get(),WICDecodeMetadataCacheOnDemand)) &&
            SUCCEEDED(decoder->GetFrame(0,&image)) && SUCCEEDED(image->GetSize(&w,&h)) &&
            w==width && h==height && SUCCEEDED(factory->CreateFormatConverter(&convert)) &&
            SUCCEEDED(convert->Initialize(image.Get(),GUID_WICPixelFormat32bppRGBA,
                WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom))))return false;
        dst.resize(stride);
        return SUCCEEDED(convert->CopyPixels(nullptr,width*4,stride,dst.data()));
    }catch(...){return false;}
    bool loop=false;
    std::atomic<float> gain{0};
    std::atomic<bool> quit{false};
    std::atomic<State> state{State::waiting};
    std::atomic<U> desired{0};
    std::mutex lock;
    Frame timing{}, held{};
    Bytes ready,front;
    U pending=~0ull;
    std::thread worker;

    using Clock=std::chrono::steady_clock;
    using Samples=std::chrono::duration<U,std::ratio<1,48000>>;
    U resume{};
    const char* audioError="audio buffer allocation failed";
    HRESULT audioStatus=S_OK;
    bool muted(){
        if(FAILED(audioStatus))
            report("{}: {} (HRESULT 0x{:08X}), continuing muted",path,audioError,unsigned(audioStatus));
        else report("{}: {}, continuing muted",path,audioError);
        Timer timer;
        auto start=Clock::now();
        while(!quit){
            U played=resume+std::chrono::duration_cast<Samples>(Clock::now()-start).count();
            if(!loop && played>=samples)return true;
            {
                std::lock_guard guard(lock);
                timing={nullptr,0,played*1000/48,0,0,0,0};
                desired=timeline.frame(played);
            }
            timer.pause();
        }
        return false;
    }
    bool play(){
        std::vector<short> pcm;
        ComPtr<IMMDeviceEnumerator> e;
        ComPtr<IMMDevice> dev;
        ComPtr<IAudioClient> c;
        ComPtr<IAudioRenderClient> r;
        ComPtr<IAudioClock> clk;
#define TRY(reason,x) do { HRESULT hr=(x); if(FAILED(hr)){audioError=reason;audioStatus=hr;return false;} } while(false)
        TRY("cannot enumerate audio devices",CoCreateInstance(__uuidof(MMDeviceEnumerator),nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&e)));
        TRY("default audio output unavailable",e->GetDefaultAudioEndpoint(eRender,eConsole,&dev));
        TRY("cannot activate audio output",dev->Activate(__uuidof(IAudioClient),CLSCTX_INPROC_SERVER,nullptr,(void**)c.GetAddressOf()));
        WAVEFORMATEX fmt{WAVE_FORMAT_PCM,2,48000,192000,4,16,0};
        TRY("cannot initialize shared PCM playback",c->Initialize(AUDCLNT_SHAREMODE_SHARED,AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM |
            AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY,600000,0,&fmt,nullptr));
        TRY("audio renderer unavailable",c->GetService(IID_PPV_ARGS(&r)));
        TRY("audio clock unavailable",c->GetService(IID_PPV_ARGS(&clk)));
        UINT32 cap=0; UINT64 hz=0;
        TRY("cannot query audio buffer size",c->GetBufferSize(&cap)); TRY("cannot query audio frequency",clk->GetFrequency(&hz));
        if(!hz || !cap){audioError="invalid audio frequency or buffer capacity";return false;}
        struct Drain {IAudioClient* c; ~Drain(){c->Stop();c->Reset();}} drain{c.Get()};
        Timer timer;
        U sent=0,last=0;
        auto progress=Clock::now();
        bool started=false;
        while(!quit){
            UINT32 pad=0; UINT64 pos=0,qpc=0;
            TRY("cannot query queued audio",c->GetCurrentPadding(&pad));
            if(pad>cap || pad>sent){audioError="invalid audio padding";return false;}
            U played=sent-pad;
            if(started){
                TRY("cannot read audio clock",clk->GetPosition(&pos,&qpc));
                if(played>last){last=played;progress=Clock::now();}
                // A full device buffer should have drained. Never infer EOS from a stall.
                else if(Clock::now()-progress>Samples(cap)){
                    audioError="audio playback stalled";
                    return false;
                }
                if(!loop && played==samples){
                    // Zero padding can precede the device by a mixer period.
                    if(double(pos)/hz>=samples/48000.0)return true;
                    played=std::clamp<U>(U(double(pos)*48000/hz),resume,samples-1);
                }
            }
            resume=played;
            UINT32 n=cap-pad;
            if(!loop)n=UINT32(std::min<U>(n,samples-sent));
            float volume=gain.load();
            if(n){
                pcm.resize(size_t(n)*2);
                for(U done=0;done<n;){
                    U start=(sent+done)%samples;
                    DWORD count=DWORD(std::min<U>({n-done,samples-start,MAXDWORD/4}));
                    if(!read(offset+4*start,pcm.data()+2*done,count*4)){
                        audioError="PCM read failed";
                        return false;
                    }
                    done+=count;
                }
                BYTE* dst=nullptr;
                TRY("cannot acquire audio buffer",r->GetBuffer(n,&dst));
                auto out=reinterpret_cast<short*>(dst);
                for(UINT32 j=0;j<n;j++){
                    U k=U(j)*2;
                    *out++=short(pcm[k]*volume);*out++=short(pcm[k+1]*volume);
                }
                TRY("cannot submit audio buffer",r->ReleaseBuffer(n,volume?0:AUDCLNT_BUFFERFLAGS_SILENT));
                sent+=n;
            }
            if(!started){
                if(quit)return false;
                TRY("cannot start audio playback",c->Start()); started=true;progress=Clock::now();
                TRY("cannot read audio clock",clk->GetPosition(&pos,&qpc));
            }
            {
                std::lock_guard<std::mutex> guard(lock);
                timing={nullptr,0,played*1000/48,sent*1000/48,qpc/10,U(double(pos)*1e6/hz),volume};
                desired=timeline.frame(played);
                state=State::frame;
            }
            timer.pause();
        }
        return false;
#undef TRY
    }
    bool run(){
        ComPtr<IWICImagingFactory> factory;
        if(FAILED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory))))return false;
        Bytes scratch;
        if(!decode(factory.Get(),0,ready))return false;
        pending=0;
        state=State::frame;
        while(!shown && !quit)Sleep(1);
        if(quit)return false;
        Timer timer;
        std::thread video([&]{
            if(FAILED(CoInitializeEx(nullptr,COINIT_MULTITHREADED))){problem("video thread COM initialization failed");quit=true;return;}
            struct Exit {~Exit(){CoUninitialize();}} exit;
            U previous=0;
            while(!quit){
                U next=desired.load();
                if(next==previous){timer.pause();continue;}
                if(!decode(factory.Get(),next,scratch)){problem("WIC frame decoding failed");quit=true;break;}
                std::lock_guard<std::mutex> guard(lock);
                ready.swap(scratch);pending=previous=next;
            }
        });
        bool ok=false;
        try {ok=play();}catch(...){}
        if(!ok && !quit){
            try {ok=muted();}catch(...){}
        }
        quit=true;video.join();
        // Even a slow presentation tick must see the final image before EOS.
        if(ok && !loop){
            U last=timeline.count()-1;
            if(!decode(factory.Get(),last,scratch)){problem("WIC final frame decoding failed");return false;}
            std::lock_guard<std::mutex> guard(lock);
            ready.swap(scratch);
            pending=last;
        }
        return ok;
    }
};
void visible(Player* p) noexcept {p->shown=true;}
Player* open(Range bytes,const char* path,bool loop,float gain,std::uint32_t& width,std::uint32_t& height) noexcept{
    try {
        if(!bytes.release)return nullptr;
        if(!bytes.read){bytes.release(bytes.context);return nullptr;}
        auto ptr=std::make_unique<Player>();
        Player* p=ptr.get();
        p->file=bytes;bytes={};p->loop=loop;p->gain=level(gain);
        p->path=path;
        if(!p->parse()){
            p->problem(p->parseError);
            return nullptr;
        }
        width=p->width;height=p->height;
        p->worker=std::thread([p]{
            bool ok=false;
            if(SUCCEEDED(CoInitializeEx(nullptr,COINIT_MULTITHREADED))){
                try{ok=p->run();}catch(...){}
                CoUninitialize();
            }
            if(!ok && !p->quit)p->problem("COM initialization or WIC frame decoding failed");
            p->state=ok?State::ended:State::failed;
        });
        return ptr.release();
    }catch(...){if(bytes.release)bytes.release(bytes.context);report("{}: movie allocation or worker creation failed",path);return nullptr;}
}
State latest(Player* p,Frame& f,float gain) noexcept{
    f={};if(!p)return State::failed;
    p->gain=level(gain);
    State s=p->state.load();
    if(s!=State::frame && s!=State::ended)return s;
    std::unique_lock<std::mutex> guard(p->lock,std::try_to_lock);
    if(guard){
        if(s==State::ended && p->pending==~0ull)return State::ended;
        if(p->pending!=~0ull){
            p->front.swap(p->ready);
            p->held.rgba=p->front.data();
            p->held.pts_us=p->timeline.pts_us(p->pending);
            p->pending=~0ull;
        }
        auto t=p->timing;t.rgba=p->held.rgba;t.pts_us=p->held.pts_us;p->held=t;
    }
    f=p->held;return f.rgba?State::frame:State::waiting;
}
void stop(Player*& p) noexcept{
    if(!p)return;
    p->quit=true;p->worker.join();delete p;p=nullptr;
}
}
