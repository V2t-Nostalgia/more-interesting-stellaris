// SPDX-License-Identifier: MPL-2.0
#pragma once

#include "registration.h"

#include <cstdint>
#include <cstdio>
#include <cstring>

namespace kit_script {

using LogFn = void (*)(const char*, ...);
using camsdk::effect_reg::EffectFactory;
using camsdk::effect_reg::EventScopeHeader;
using camsdk::effect_reg::PdxString;
namespace reg = camsdk::effect_reg;

inline constexpr std::uintptr_t kBufferVtable = 0x24E8CA0;
inline constexpr std::uintptr_t kBufferReserve = 0x1834C0;
inline constexpr std::uintptr_t kStreamCtor = 0x1D0D160;
inline constexpr std::uintptr_t kStreamDtor = 0x1D0D280;
inline constexpr std::uintptr_t kLexerCtor = 0x1D7B960;
inline constexpr std::uintptr_t kLexerDtor = 0x1D7BA30;
inline constexpr std::uintptr_t kLexerVtable = 0x2785E40;
inline constexpr std::uintptr_t kReaderCtor = 0x1D72F20;
inline constexpr std::uintptr_t kReaderDtor = 0x1D73090;
inline constexpr std::uintptr_t kEffectPostInit = 0x43CD30;
inline constexpr std::uintptr_t kEffectPostValidate = 0x43CE30;
inline constexpr std::uintptr_t kTriggerDatabase = 0x335A418;
inline constexpr std::uintptr_t kTriggerPostInit = 0x3DBAF0;
inline constexpr std::uintptr_t kTriggerPostValidate = 0x3DBA80;
inline constexpr std::uintptr_t kEmptyDescription = 0x1CBDD0;
inline constexpr std::uintptr_t kBooleanTemplateVtable = 0x268DE50;
inline constexpr std::uint64_t kScopePlanet = 2;

inline LogFn g_log = nullptr;
inline std::uintptr_t g_image = 0;
inline unsigned g_reports = 0;
inline bool g_skip_post = false;
inline long long g_read_ticks = 0;
inline long long g_post_ticks = 0;

template <typename Fn>
inline Fn At(std::uintptr_t rva) { return reinterpret_cast<Fn>(g_image + rva); }

struct Compiled {
  void* root;
  unsigned children;
};

inline bool Compile(const char* text, std::uint64_t mask, Compiled* out) {
  const auto& rvas = reg::kStellaris462Rvas;
  struct Buffer { void* vtable; char* data; std::uint32_t capacity; std::uint32_t size; };
  alignas(16) static std::uint8_t stream[0x200];
  alignas(16) static std::uint8_t lexer[0x200];
  alignas(16) static std::uint8_t reader[0x800];
  std::memset(stream, 0, sizeof(stream));
  std::memset(lexer, 0, sizeof(lexer));
  std::memset(reader, 0, sizeof(reader));
  out->root = nullptr;
  out->children = 0;
  bool ok = false;
  __try {

    const auto length = static_cast<std::uint32_t>(std::strlen(text));
    const std::uint32_t size = length + 1;
    Buffer buffer{reinterpret_cast<void*>(g_image + kBufferVtable), nullptr, 0, 0};
    At<void (*)(Buffer*, std::uint32_t)>(kBufferReserve)(&buffer, size + 1);
    buffer.size = size;
    std::memcpy(buffer.data, text, length);
    buffer.data[length] = '\n';
    buffer.data[size] = 0;
    At<void* (*)(void*, Buffer*, std::uint32_t, std::uint32_t, std::uint8_t)>(kStreamCtor)(stream, &buffer, 1, 0, 0);
    At<void* (*)(void*, void*, std::uint32_t)>(kLexerCtor)(lexer, stream, 0);
    *reinterpret_cast<void**>(lexer) = reinterpret_cast<void*>(g_image + kLexerVtable);
    At<void* (*)(void*, void*)>(kReaderCtor)(reader, lexer);
    void* root = At<void* (*)(std::size_t)>(rvas.op_new)(0xC0);
    At<void* (*)(void*)>(rvas.effect_ctor)(root);
    static_cast<std::uint8_t*>(root)[0x88] = 1;
    auto** vtable = *static_cast<void***>(root);
    LARGE_INTEGER before_read, after_read, after_post;
    QueryPerformanceCounter(&before_read);
    reinterpret_cast<void (*)(void*, void*, std::uint64_t)>(vtable[1])(root, reader, mask);
    QueryPerformanceCounter(&after_read);
    if (!g_skip_post) {
      At<void (*)(void*)>(kEffectPostInit)(*reinterpret_cast<void**>(g_image + rvas.effect_db_pinstance));
      At<void (*)(void*)>(kEffectPostValidate)(*reinterpret_cast<void**>(g_image + rvas.effect_db_pinstance));
      At<void (*)(void*)>(kTriggerPostInit)(*reinterpret_cast<void**>(g_image + kTriggerDatabase));
      At<void (*)(void*)>(kTriggerPostValidate)(*reinterpret_cast<void**>(g_image + kTriggerDatabase));
    }
    QueryPerformanceCounter(&after_post);
    g_read_ticks = after_read.QuadPart - before_read.QuadPart;
    g_post_ticks = after_post.QuadPart - after_read.QuadPart;
    out->root = root;
    out->children = *reinterpret_cast<std::uint32_t*>(static_cast<std::uint8_t*>(root) + 0x1C);

    At<void (*)(void*)>(kReaderDtor)(reader);
    At<void (*)(void*)>(kLexerDtor)(lexer);
    At<void (*)(void*)>(kStreamDtor)(stream);
    if (buffer.data != nullptr) At<void (*)(void*)>(rvas.op_delete_sized)(buffer.data);
    ok = true;
  } __except (EXCEPTION_EXECUTE_HANDLER) {
    g_log("MISX script compile fault code=%08lx text=[%s]\n", GetExceptionCode(), text);
  }
  return ok;
}

inline bool Execute(const Compiled& compiled, const EventScopeHeader* scope) {
  __try {
    auto** vtable = *static_cast<void***>(compiled.root);
    reinterpret_cast<void (*)(void*, const EventScopeHeader*)>(vtable[10])(compiled.root, scope);
    return true;
  } __except (EXCEPTION_EXECUTE_HANDLER) {
    g_log("MISX script execute fault code=%08lx\n", GetExceptionCode());
    return false;
  }
}

inline void Release(Compiled* compiled) {
  if (compiled->root == nullptr) return;
  auto** vtable = *static_cast<void***>(compiled->root);
  reinterpret_cast<void* (*)(void*, std::uint32_t)>(vtable[0])(compiled->root, 1);
  compiled->root = nullptr;
}

struct alignas(8) YesEffect {
  void* const* vtable0;
  void* const* vtable1;
  std::uint8_t base[0xB0];
  std::uint8_t value;
  std::uint8_t pad[7];
};

inline void* g_report_vtable[reg::kCEffectVtableSlots]{};
inline void* g_vtable1[reg::kSecondaryVtableSlots]{};
inline void* g_report_factory[2]{};

inline void* __fastcall Destroy(YesEffect* self, std::uint32_t flags) {
  At<void (*)(void*)>(reg::kStellaris462Rvas.effect_dtor)(self);
  if ((flags & 1U) != 0U) At<void (*)(void*, std::size_t)>(reg::kStellaris462Rvas.op_delete_sized)(self, sizeof(YesEffect));
  return self;
}
inline void* __fastcall DestroySecondary(void* part, std::uint32_t flags) {
  return Destroy(reinterpret_cast<YesEffect*>(static_cast<std::uint8_t*>(part) - 8), flags);
}
inline void* MakeYes(void* const* vtable) {
  void* memory = At<void* (*)(std::size_t)>(reg::kStellaris462Rvas.op_new)(sizeof(YesEffect));
  std::memset(memory, 0, sizeof(YesEffect));
  At<void* (*)(void*)>(reg::kStellaris462Rvas.effect_ctor)(memory);
  auto* effect = static_cast<YesEffect*>(memory);
  effect->vtable0 = vtable;
  effect->vtable1 = g_vtable1;
  return effect;
}
inline void* __fastcall CreateReport(EffectFactory*) { return MakeYes(g_report_vtable); }
inline std::uint64_t __fastcall AnyScope(const YesEffect*) { return ~0ULL; }

inline void Fill(void** vtable, void* execute, void* scopes) {
  const auto& rvas = reg::kStellaris462Rvas;
  std::memcpy(vtable, reinterpret_cast<void* const*>(g_image + rvas.effect_base_vtable0), sizeof(void*) * reg::kCEffectVtableSlots);
  vtable[0] = reinterpret_cast<void*>(&Destroy);
  vtable[1] = reinterpret_cast<void*>(g_image + rvas.bool_effect_read_slot1);
  vtable[3] = reinterpret_cast<void*>(g_image + rvas.bool_effect_read_value_slot3);
  vtable[7] = reinterpret_cast<void*>(g_image + kEmptyDescription);
  vtable[11] = execute;
  vtable[17] = scopes;
  vtable[18] = reinterpret_cast<void* const*>(g_image + kBooleanTemplateVtable)[18];
}

inline bool Add(const char* word, const char* documentation, void** factory_vtable, void* create) {
  const auto& rvas = reg::kStellaris462Rvas;
  factory_vtable[0] = reinterpret_cast<void*>(g_image + rvas.effect_factory_dtor);
  factory_vtable[1] = create;
  PdxString name{};
  At<PdxString* (*)(PdxString*, const char*)>(rvas.cstring_ctor_cstr)(&name, word);
  const std::uint32_t token = At<std::uint32_t (*)(const PdxString*, bool)>(rvas.lexer_create_dynamic_token)(&name, false);
  At<void (*)(PdxString*)>(rvas.cstring_dtor)(&name);
  void* database = *reinterpret_cast<void**>(g_image + rvas.effect_db_pinstance);
  auto* factory = static_cast<EffectFactory*>(At<void* (*)(std::size_t)>(rvas.op_new)(sizeof(EffectFactory)));
  if (token == 0 || database == nullptr || factory == nullptr) return false;
  factory->vtable = factory_vtable;
  factory->documentation = documentation;
  At<void (*)(void*, std::uint32_t, EffectFactory*)>(rvas.effect_db_register)(database, token, factory);
  return true;
}

inline thread_local bool* result{};
inline void OnReport(YesEffect* effect,const EventScopeHeader*) {
  if(result && effect->value)*result=true;
}
inline bool RegisterReport() {
  const auto& rvas = reg::kStellaris462Rvas;
  std::memcpy(g_vtable1, reinterpret_cast<void* const*>(g_image + rvas.effect_base_vtable1), sizeof(g_vtable1));
  g_vtable1[0] = reinterpret_cast<void*>(&DestroySecondary);
  Fill(g_report_vtable, reinterpret_cast<void*>(&OnReport), reinterpret_cast<void*>(&AnyScope));
  return Add("mis_internal_condition_pass", "Internal condition result",
             g_report_factory, reinterpret_cast<void*>(&CreateReport));
}
inline bool CompileScript(const mis_script& script,uint64_t mask,Compiled* out) noexcept try {
  if(script.kind==MIS_EFFECT)return Compile(script.text,mask,out);
  static const bool ready=RegisterReport();
  if(!ready)return false;
  auto body=std::string("if = { limit = { ")+script.text+"\n } mis_internal_condition_pass = yes }";
  return Compile(body.c_str(),mask,out);
}catch(...){return false;}
inline bool Test(const Compiled& code,const EventScopeHeader* scope) {
  bool passed=false;
  auto outer=result;
  result=&passed;
  bool ran=Execute(code,scope);
  result=outer;
  return ran && passed;
}
}
