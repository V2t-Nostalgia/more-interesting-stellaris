// SPDX-License-Identifier: MPL-2.0
#pragma once

#include <cstring>
#include <span>
#include "../../versions/generated/windows_inline_layouts_462.hpp"

namespace iag::native_runtime::windows_layouts {

inline bool PopulateMovePayload(std::string_view build, std::size_t profile_size,
    std::size_t coordinate_size, std::uintptr_t image_base, std::uintptr_t vtable,
    std::span<std::byte> output, std::span<const std::byte> coordinate,
    std::uint32_t fleet) {
  const auto* layout = MoveFor(build);
  if (!layout || profile_size != layout->size || coordinate_size != layout->coordinate_size ||
      output.size() != layout->size || coordinate.size() != layout->coordinate_size ||
      vtable != image_base + layout->vtable_rva) return false;
  std::uintptr_t actual_vtable = 0;
  std::memcpy(&actual_vtable, output.data() + layout->vptr, sizeof(actual_vtable));
  if (actual_vtable != vtable) return false;

  std::memcpy(output.data() + layout->fleet, &fleet, sizeof(fleet));
  std::memcpy(output.data() + layout->target, coordinate.data(), coordinate.size());
  return true;
}

}
