// SPDX-License-Identifier: MPL-2.0
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>

namespace iag::native_runtime {

class MemoryReader {
 public:
  explicit MemoryReader(bool cache_ranges = false) noexcept : cache_ranges_(cache_ranges) {}

  [[nodiscard]] bool Copy(std::uintptr_t address, void* out, std::size_t size) noexcept;

  template <typename T>
  [[nodiscard]] bool Read(const void* base, std::size_t offset, T& value) noexcept {
    static_assert(std::is_trivially_copyable_v<T>);
    const auto address = reinterpret_cast<std::uintptr_t>(base);
    return address && offset <= (std::numeric_limits<std::uintptr_t>::max)() - address &&
        Copy(address + offset, &value, sizeof(value));
  }

 private:
#if defined(_WIN32)
  struct Range { std::uintptr_t begin = 0; std::uintptr_t end = 0; };
  std::array<Range, 4> ranges_{};
  std::size_t next_ = 0;
  bool cache_ranges_;
#else
  [[maybe_unused]] bool cache_ranges_;
#endif
};

}
