// SPDX-License-Identifier: MPL-2.0
#include "iag_native_runtime/memory_reader.h"
#include <cstring>
#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif
namespace iag::native_runtime {
namespace {
#if defined(_WIN32) && defined(_MSC_VER)
int ReadFaultFilter(unsigned long code) noexcept {
  return code == EXCEPTION_ACCESS_VIOLATION || code == EXCEPTION_IN_PAGE_ERROR ||
      code == 0x80000001UL /* STATUS_GUARD_PAGE_VIOLATION */
      ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH;
}

bool CheckedCopy(void* out, const void* source, std::size_t size) noexcept {
  __try {
    std::memcpy(out, source, size);
    return true;
  } __except (ReadFaultFilter(GetExceptionCode())) {
    return false;
  }
}

#endif
}
bool MemoryReader::Copy(std::uintptr_t address, void* out, std::size_t size) noexcept {
  if (!address || !out || !size || size > (std::numeric_limits<std::uintptr_t>::max)() - address)
    return false;
#if defined(_WIN32)
  const auto end = address + size;
  for (auto cursor = address; cursor < end;) {
    std::uintptr_t region_end = 0;
    if (cache_ranges_) {
      for (const auto& range : ranges_)
        if (cursor >= range.begin && cursor < range.end) { region_end = range.end; break; }
    }
    if (!region_end) {
      MEMORY_BASIC_INFORMATION info{};
      if (::VirtualQuery(reinterpret_cast<const void*>(cursor), &info, sizeof(info)) != sizeof(info) ||
          info.State != MEM_COMMIT || (info.Protect & PAGE_GUARD)) return false;
      switch (info.Protect & 0xffU) {
        case PAGE_READONLY: case PAGE_READWRITE: case PAGE_WRITECOPY:
        case PAGE_EXECUTE_READ: case PAGE_EXECUTE_READWRITE: case PAGE_EXECUTE_WRITECOPY: break;
        default: return false;
      }
      const auto begin = reinterpret_cast<std::uintptr_t>(info.BaseAddress);
      region_end = begin + info.RegionSize;
      if (region_end <= cursor) return false;
      if (cache_ranges_) {
        ranges_[next_] = {begin, region_end};
        next_ = (next_ + 1U) % ranges_.size();
      }
    }
    cursor = region_end;
  }
#if defined(_MSC_VER)
  return CheckedCopy(out, reinterpret_cast<const void*>(address), size);
#else
  SIZE_T copied = 0;
  return ::ReadProcessMemory(::GetCurrentProcess(), reinterpret_cast<const void*>(address),
                             out, size, &copied) && copied == size;
#endif
#endif
}

}
