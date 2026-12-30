// SPDX-License-Identifier: MPL-2.0
#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>
namespace iag::native_runtime::windows_layouts {
struct MoveLayout { std::size_t size,vptr,coordinate_size,fleet,target,queue,queue_to_front; std::uintptr_t vtable_rva,factory_rva; };
inline constexpr std::string_view kBuild = "sha256:acacab222b23eac42b350ce6f0eb951b036cde3c6f282625dee33b2b3e710f38";
inline constexpr MoveLayout kMove{88U,0U,40U,32U,40U,80U,81U,39440024U,11982416U};
inline constexpr std::array<unsigned char,32> kMoveFactoryPrefix{72,131,236,40,185,88,0,0,0,232,66,247,103,1,72,137,68,36,48,199,64,8,255,255,255,255,51,210,137,80,12,199};
inline const MoveLayout* MoveFor(std::string_view build) { return build==kBuild ? &kMove : nullptr; }
}
