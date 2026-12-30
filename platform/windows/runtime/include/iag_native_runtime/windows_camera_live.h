// SPDX-License-Identifier: MPL-2.0
#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <optional>
#include <string>

#include "iag_native_runtime/game_api.h"
#include "iag_native_runtime/memory_reader.h"
#include "iag_native_runtime/windows_camera.h"

namespace iag::native_runtime::camera_462 {

struct LiveMemoryAdapter {
  MemoryReader reader{true};

  template <typename T>
  [[nodiscard]] bool Read(std::uintptr_t address, T& value) noexcept {
    if (address == 0U) return false;
    return reader.Copy(address, &value, sizeof(T));
  }
};

struct LiveCameraOps {
  const GameApi& game;
  LiveMemoryAdapter mem{};

  [[nodiscard]] LiveMemoryAdapter& reader() noexcept { return mem; }
  [[nodiscard]] std::uintptr_t module_base() const noexcept { return game.Address(0U); }
  [[nodiscard]] std::uintptr_t idler_vtable_rva() const noexcept {
    return game.profile().producer_queries.in_game_idler_vtable;
  }

  [[nodiscard]] bool VerifyBindings(std::string& error) {
    return VerifyCameraBindings(
        game.profile().build_id,
        module_base(),
        [this](std::uintptr_t addr, void* out, std::size_t size) noexcept {
          return mem.reader.Copy(addr, out, size);
        },
        error);
  }

  void AbortObjectFocus(std::uintptr_t cam) const noexcept {
    using Fn = void(__fastcall*)(void*);
    game.FunctionAt<Fn>(kFnAbortObjectFocus.rva)(reinterpret_cast<void*>(cam));
  }

  void ResetToGalaxy(std::uintptr_t cam) const noexcept {
    using Fn = void(__fastcall*)(void*);
    game.FunctionAt<Fn>(kFnResetToGalaxy.rva)(reinterpret_cast<void*>(cam));
  }

  [[nodiscard]] bool CanEnterSystem(std::uintptr_t cam,
                                    std::uintptr_t galactic_obj) const noexcept {
    using Fn = bool(__fastcall*)(void*, const void*);
    return game.FunctionAt<Fn>(kFnCanEnterSystem.rva)(
        reinterpret_cast<void*>(cam), reinterpret_cast<const void*>(galactic_obj));
  }

  void EnterSystem(std::uintptr_t cam, std::uintptr_t galactic_obj) const noexcept {
    using Fn = void(__fastcall*)(void*, const void*);
    game.FunctionAt<Fn>(kFnEnterSystem.rva)(
        reinterpret_cast<void*>(cam), reinterpret_cast<const void*>(galactic_obj));
  }

  void FocusObject(std::uintptr_t cam, std::uintptr_t selectable_ptr) const noexcept {
    using Fn = void(__fastcall*)(void*, const void*);
    game.FunctionAt<Fn>(kFnFocusObject.rva)(
        reinterpret_cast<void*>(cam), reinterpret_cast<const void*>(selectable_ptr));
  }

  bool InputActive(std::uintptr_t cam) const {
    return *reinterpret_cast<const unsigned char*>(cam + kDragOffset) != 0;
  }
  bool CameraLocked(std::uintptr_t cam) const {
    return *reinterpret_cast<const unsigned char*>(cam + kLockOffset) ||
           *reinterpret_cast<const unsigned char*>(module_base() + kGlobalLock) ||
           *reinterpret_cast<const unsigned char*>(module_base() + kSearchCombat);
  }

  template<class Fn>
  static Fn Spatial(std::uintptr_t ptr, std::size_t slot) {
    return reinterpret_cast<Fn>((*reinterpret_cast<const std::uintptr_t* const*>(ptr))[slot]);
  }
  std::uint32_t SystemOf(std::uintptr_t ptr) const {
    using Coord = const CelestialCoordinateAbi*(__fastcall*)(std::uintptr_t);
    return Spatial<Coord>(ptr, 1)(ptr)->origin_system_id;
  }
  Vec3f Position(std::uintptr_t ptr) const {
    using GetPosition = Vec3f*(__fastcall*)(std::uintptr_t, Vec3f*);
    Vec3f position{};
    Spatial<GetPosition>(ptr, 2)(ptr, &position);
    return position;
  }
  bool Visible(int type, std::uintptr_t obj, std::uintptr_t ptr) {
    using Valid = bool(__fastcall*)(std::uintptr_t);
    if (!Spatial<Valid>(ptr, 4)(ptr)) return false;
    if (type == kSelectableShip) {
      std::uint32_t fleet_id;
      if (!mem.Read(ptr + kShipSpatialFleetOffset, fleet_id)) return false;
      const auto& row = kSelectables[kSelectableFleet];
      obj = ResolveDatabaseObject(mem, module_base(), row.database_rva, row.null_rva, row.id_offset, fleet_id);
    } else if (type != kSelectableFleet) {
      return true;
    }
    using CanSee = bool(__fastcall*)(const void*, std::uintptr_t, bool);
    return obj && game.FunctionAt<CanSee>(kFnCanSee.rva)(game.LocalObservedCountry(), obj, false);
  }

  void WriteCameraPose(std::uintptr_t cam,
                       const CameraState6& cur,
                       const CameraState6& tgt,
                       std::optional<std::int32_t> snappoint,
                       std::optional<std::uint32_t> last_system_id) const noexcept {
    auto* base = reinterpret_cast<unsigned char*>(cam);
    std::memcpy(base + kStateCurrentOffset, &cur, sizeof(cur));
    std::memcpy(base + kStateTargetOffset, &tgt, sizeof(tgt));
    if (snappoint.has_value()) {
      const std::int32_t sp = *snappoint;
      std::memcpy(base + kSnapPointOffset, &sp, sizeof(sp));
    }
    if (last_system_id.has_value()) {
      const std::uint32_t ls = *last_system_id;
      std::memcpy(base + kLastSystemOffset, &ls, sizeof(ls));
    }
  }

  void UpdateInternalCamera(std::uintptr_t cam) const noexcept {
    using Fn = void(__fastcall*)(void*);
    game.FunctionAt<Fn>(kFnUpdateInternalCamera.rva)(reinterpret_cast<void*>(cam));
  }

  void UpdateClipPlanes(std::uintptr_t cam) const noexcept {
    using Fn = void(__fastcall*)(void*);
    game.FunctionAt<Fn>(kFnUpdateClipPlanes.rva)(reinterpret_cast<void*>(cam));
  }
};

}
