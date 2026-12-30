// SPDX-License-Identifier: MPL-2.0
#include <windows.h>
#include <cmath>
#include <cstdarg>
#include "session.cpp"
#include "life/frame_source.h"
#include "refs/bind.h"
#include <algorithm>
#include <array>
#include <memory>
#include <vector>
#include <map>

using namespace iag::native_runtime;

static auto& g_game=session::game;
static void Log(const char* fmt,...){
 char b[640]{};va_list args;va_start(args,fmt);vsnprintf(b,sizeof b,fmt,args);va_end(args);
 mis::diagnostic(b);
}
#include "call.h"
#include <language_source.h>
#include "catalog.h"
#include "frame.inc"
bool catalog::current_movie(const void* g,uint64_t id) noexcept{return valid()&&world==g&&generation==id;}
#include "site.inc"
#include "sync.inc"

#include "wire.inc"
#include "context.inc"
#include "shared.inc"
#include "movie_camera.inc"
