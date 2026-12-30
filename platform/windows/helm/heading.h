// SPDX-License-Identifier: MPL-2.0
#include <memory>
#include <iag_native_runtime/windows_inline_layout.h>
#include "offset36.h"
namespace heading {
static void trace(const char* format,...) noexcept {
 const auto root=mis_private_user();
 if(!root)return;
 wchar_t file[MAX_PATH*2];
 if(swprintf_s(file,L"%s\\logs\\helm-orders.log",root)<0)return;
 FILE* stream{};
 if(_wfopen_s(&stream,file,L"ab"))return;
 va_list args;
 va_start(args,format);
 fprintf(stream,"%llu ",GetTickCount64());
 vfprintf(stream,format,args);
 va_end(args);
 fputc('\n',stream);
 fclose(stream);
}
struct Ticket {
 helm::Seat seat;
 uint64_t revision{},id{};
 long long x{},y{};
 unsigned previous{};
 uintptr_t order{};
 unsigned short serial{};
};
static Ticket pending,confirmed;
static uint64_t sequence;

struct Arrival { helm::Leg leg{}; unsigned serial{}; };
static Arrival arrival;
static void reset(){pending={};confirmed={};arrival={};}
}
