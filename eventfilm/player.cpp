// SPDX-License-Identifier: MPL-2.0
#define NOMINMAX
#include "player.h"
#include <windows.h>
#include <wincodec.h>
#include <cstring>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <wrl/client.h>
#include <thread>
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
    Bytes bytes;
    std::vector<std::pair<DWORD,DWORD>> index;
    DWORD width{},height{},stride{},samples{},offset{};
    std::atomic<bool> shown{false};
    DWORD word(size_t at) const {
        DWORD x;
        memcpy(&x,bytes.data()+at,4);
        return x;
    }
    bool parse(){
        if(bytes.size()<16 || bytes.size()>(16u<<20) || memcmp(bytes.data(),"MJF1",4))return false;
        width=word(4);height=word(8);
        DWORD n=word(12);
        if(!n || n>900 || width<2 || height<2 || width>2048 || height>2048 ||
           width*height>2097152)return false;
        stride=width*height*4;
        samples=n*1600;
        offset=16;
        for(DWORD i=0;i<n;i++){
            if(offset+4>bytes.size())return false;
            DWORD size=word(offset);
            offset+=4;
            if(size<4 || size>bytes.size()-offset)return false;
            index.emplace_back(offset,size);
            offset+=size;
        }
        return bytes.size()-offset==samples*4;
    }
    bool decode(IWICImagingFactory* factory,U frame,Bytes& dst){
        auto [at,size]=index[frame%index.size()];
        ComPtr<IWICStream> stream;
        ComPtr<IWICBitmapDecoder> decoder;
        ComPtr<IWICBitmapFrameDecode> image;
        ComPtr<IWICFormatConverter> convert;
        UINT w=0,h=0;
        return SUCCEEDED(factory->CreateStream(&stream)) &&
            SUCCEEDED(stream->InitializeFromMemory(bytes.data()+at,size)) &&
            SUCCEEDED(CoCreateInstance(CLSID_WICJpegDecoder,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&decoder))) &&
            SUCCEEDED(decoder->Initialize(stream.Get(),WICDecodeMetadataCacheOnDemand)) &&
            SUCCEEDED(decoder->GetFrame(0,&image)) && SUCCEEDED(image->GetSize(&w,&h)) &&
            w==width && h==height && SUCCEEDED(factory->CreateFormatConverter(&convert)) &&
            SUCCEEDED(convert->Initialize(image.Get(),GUID_WICPixelFormat32bppRGBA,
                WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom)) &&
            SUCCEEDED(convert->CopyPixels(nullptr,width*4,stride,dst.data()));
    }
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

    bool play(const short* pcm){
        ComPtr<IMMDeviceEnumerator> e;
        ComPtr<IMMDevice> dev;
        ComPtr<IAudioClient> c;
        ComPtr<IAudioRenderClient> r;
        ComPtr<IAudioClock> clk;
#define TRY(x) if(FAILED(x))return false
        TRY(CoCreateInstance(__uuidof(MMDeviceEnumerator),nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&e)));
        TRY(e->GetDefaultAudioEndpoint(eRender,eConsole,&dev));
        TRY(dev->Activate(__uuidof(IAudioClient),CLSCTX_INPROC_SERVER,nullptr,(void**)c.GetAddressOf()));
        WAVEFORMATEX fmt{WAVE_FORMAT_PCM,2,48000,192000,4,16,0};
        TRY(c->Initialize(AUDCLNT_SHAREMODE_SHARED,AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM |
            AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY,600000,0,&fmt,nullptr));
        TRY(c->GetService(IID_PPV_ARGS(&r)));
        TRY(c->GetService(IID_PPV_ARGS(&clk)));
        UINT32 cap=0; UINT64 hz=0;
        TRY(c->GetBufferSize(&cap)); TRY(clk->GetFrequency(&hz));
        if(!hz || !cap)return false;
        struct Drain {IAudioClient* c; ~Drain(){c->Stop();c->Reset();}} drain{c.Get()};
        Timer timer;
        U sent=0,last=0,progress=GetTickCount64();
        bool started=false;
        while(!quit){
            UINT32 pad=0; UINT64 pos=0,qpc=0;
            TRY(c->GetCurrentPadding(&pad));
            if(pad>cap || pad>sent)return false;
            U played=sent-pad;
            if(started){
                TRY(clk->GetPosition(&pos,&qpc));
                if(played>last){last=played;progress=GetTickCount64();}
                if(GetTickCount64()-progress>1500)return false;
                if(!loop && played==samples){
                    // Zero padding can precede the device by a mixer period.
                    if(double(pos)/hz>=samples/48000.0 || GetTickCount64()-progress>80)return true;
                    played=samples-1;
                }
            }
            UINT32 n=cap-pad;
            if(!loop)n=UINT32(std::min<U>(n,samples-sent));
            float volume=gain.load();
            if(n){
                BYTE* dst=nullptr;
                TRY(r->GetBuffer(n,&dst));
                auto out=reinterpret_cast<short*>(dst);
                for(UINT32 j=0;j<n;j++){
                    U k=((sent+j)%samples)*2;
                    *out++=short(pcm[k]*volume);*out++=short(pcm[k+1]*volume);
                }
                TRY(r->ReleaseBuffer(n,volume?0:AUDCLNT_BUFFERFLAGS_SILENT));
                sent+=n;
            }
            if(!started){
                if(quit)return false;
                TRY(c->Start()); started=true;
                TRY(clk->GetPosition(&pos,&qpc));
            }
            {
                std::lock_guard<std::mutex> guard(lock);
                timing={nullptr,0,played*1000/48,sent*1000/48,qpc/10,U(double(pos)*1e6/hz),volume};
                desired=played/1600;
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
        std::vector<short> pcm(samples*2);
        memcpy(pcm.data(),bytes.data()+offset,samples*4);
        ready.resize(stride);front.resize(stride);Bytes scratch(stride);
        if(!decode(factory.Get(),0,ready))return false;
        pending=0;
        state=State::frame;
        while(!shown && !quit)Sleep(1);
        if(quit)return false;
        Timer timer;
        std::thread video([&]{
            if(FAILED(CoInitializeEx(nullptr,COINIT_MULTITHREADED))){quit=true;return;}
            struct Exit {~Exit(){CoUninitialize();}} exit;
            U previous=0;
            while(!quit){
                U next=desired.load();
                if(next==previous){timer.pause();continue;}
                if(!decode(factory.Get(),next,scratch)){quit=true;break;}
                std::lock_guard<std::mutex> guard(lock);
                ready.swap(scratch);pending=previous=next;
            }
        });
        bool ok=false;
        try {ok=play(pcm.data());}catch(...){}
        quit=true;video.join();
        return ok;
    }
};
void visible(Player* p) noexcept {p->shown=true;}
Player* open(Bytes&& bytes,bool loop,float gain) noexcept{
    try {
        auto ptr=std::make_unique<Player>();
        Player* p=ptr.get();
        p->bytes=std::move(bytes);p->loop=loop;p->gain=level(gain);
        if(!p->parse())return nullptr;
        p->worker=std::thread([p]{
            bool ok=false;
            if(SUCCEEDED(CoInitializeEx(nullptr,COINIT_MULTITHREADED))){
                try{ok=p->run();}catch(...){}
                CoUninitialize();
            }
            p->state=ok?State::ended:State::failed;
        });
        return ptr.release();
    }catch(...){return nullptr;}
}
State latest(Player* p,Frame& f,float gain) noexcept{
    f={};if(!p)return State::failed;
    p->gain=level(gain);
    State s=p->state.load();
    if(s!=State::frame)return s;
    std::unique_lock<std::mutex> guard(p->lock,std::try_to_lock);
    if(guard){
        if(p->pending!=~0ull){
            p->front.swap(p->ready);
            p->held.rgba=p->front.data();
            p->held.pts_us=p->pending*1000000/30;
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
