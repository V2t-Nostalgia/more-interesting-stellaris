// SPDX-License-Identifier: MPL-2.0
using U=uintptr_t;
template<class T=U> T& mem(U x,int i=0){return *reinterpret_cast<T*>(x+i);}
const U image=U(GetModuleHandleW(nullptr)),manager=image+0x2ab1190;
const char* title(U s){return !s?"-":(mem(s,40)<16?(char*)(s+16):(char*)mem(s,16));}
U lookup(unsigned h){
 if(!h||(h>>24)>=8)return 0;
 auto c=mem(mem(mem(image+0x339af40),0x440));
 if(!c)return 0;
 auto p=mem(c,8+8*(h>>24));
 return p&&mem(p)==image+0x27769f0&&mem<unsigned>(p,80)==h&&mem(p,8)&&mem<int>(mem(p,8),12)==1?p:0;
}
U current(){return lookup(mem<unsigned>(manager,160));}
#ifdef MUSIC_PROBE
void trace(){
 static U last;
 if(GetTickCount64()-last<100)return;
 last=GetTickCount64();
 auto p=current();
 auto c=mem(mem(mem(image+0x339af40),0x440));
 auto time=mem<unsigned>(manager,168);
 Log("track %llu %s %d %x %d %.4f %u %lld",last,title(mem(manager,152)),mem<int>(manager,176),mem<unsigned>(manager,160),p?mem<int>(p,20):-1,p?mem<float>(p,64):0.,(time&65535)*60+(time>>16),p?mem<long long>(p,56):0LL);
 for(int i=0;c&&i<8;i++){
  U q=mem(c,8+i*8);
  if(q&&q!=p&&mem(q)==image+0x27769f0&&mem<int>(q,20))
    Log("tail %llu %x %d %.4f",last,mem<unsigned>(q,80),mem<int>(q,20),mem<float>(q,64));
 }
}
#else
void trace(){}
#endif
#include "controls.inc"
