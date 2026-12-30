// SPDX-License-Identifier: MPL-2.0
#pragma once

#include <array>
#include <charconv>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <optional>
#include <span>
#include <string>
#include <string_view>

#include "../../versions/generated/windows_camera_462.hpp"

namespace iag::native_runtime::camera_462 {

inline constexpr std::uint32_t kInvalidObjectId = 0xffffffffU;
inline constexpr std::int32_t kNoFocusType = 0xa;
inline constexpr std::int32_t kSelectableShip = 0;
inline constexpr std::int32_t kSelectablePlanet = 2;
inline constexpr std::int32_t kSelectableFleet = 3;
inline constexpr std::int32_t kSelectableGalacticObject = 4;

struct CameraState6 {
  float x = 0.0f;
  float y = 0.0f;
  float z = 0.0f;
  float zoom = 0.0f;
  float pitch = 0.0f;
  float yaw = 0.0f;
};
static_assert(sizeof(CameraState6) == 24U);

struct Vec3f {
  float x = 0.0f;
  float y = 0.0f;
  float z = 0.0f;
};
static_assert(sizeof(Vec3f) == 12U);

struct CameraCoordWire {
  std::int64_t x_q15 = 0;
  std::int64_t y_q15 = 0;
  std::int64_t z_q15 = 0;
  std::int64_t zoom_q15 = 0;
  std::int64_t pitch_q15 = 0;
  std::int64_t yaw_q15 = 0;
  std::uint32_t system_id = kInvalidObjectId;
  std::int32_t snappoint = 0;
};

struct alignas(8) CelestialCoordinateAbi {
  std::uintptr_t vtable = 0U;
  std::int64_t x_1e5 = 0;
  std::int64_t y_2d_1e5 = 0;
  std::int64_t z_height_1e5 = 0;
  std::uint32_t origin_system_id = kInvalidObjectId;
  std::uint8_t flag_24 = 0U;
  std::uint8_t flag_25 = 0U;
  std::uint16_t pad_26 = 0U;
};
static_assert(sizeof(CelestialCoordinateAbi) == 0x28U);
static_assert(offsetof(CelestialCoordinateAbi, x_1e5) == 0x08U);
static_assert(offsetof(CelestialCoordinateAbi, y_2d_1e5) == 0x10U);
static_assert(offsetof(CelestialCoordinateAbi, z_height_1e5) == 0x18U);
static_assert(offsetof(CelestialCoordinateAbi, origin_system_id) == 0x20U);

struct CameraSnapshot {
  bool valid = false;
  bool is_dragging = false;
  CameraState6 current{};
  CameraState6 target{};
  Vec3f eye_pos{};
  Vec3f look_at{};
  float near_plane = 0.0f;
  float far_plane = 0.0f;
  std::int32_t snappoint = 0;
  std::uint32_t pending_system_id = kInvalidObjectId;
  std::uint32_t current_system_id = kInvalidObjectId;
  std::uint32_t last_system_id = kInvalidObjectId;
  std::int32_t focus_type = kNoFocusType;
  std::uint32_t focus_id = kInvalidObjectId;

  [[nodiscard]] bool in_system() const noexcept {
    return current_system_id != kInvalidObjectId;
  }
  [[nodiscard]] bool has_focus() const noexcept {
    return focus_type >= 0 && focus_type < kNoFocusType && focus_id != kInvalidObjectId;
  }
};

struct SavedPlayerCamera {
  bool captured = false;
  std::uintptr_t idler_address = 0U;
  std::uint64_t restore_at_ms = 0;
  std::uintptr_t world = 0;
  std::uint64_t world_generation = 0;
  std::uint32_t country_id = kInvalidObjectId;
  CameraSnapshot snapshot{};
  CameraSnapshot last{};
  std::string scope;
};

enum class CameraTargetKind {
  kRead,
  kWorldCoord,
  kSystem,
  kPlanet,
  kFleet,
  kShip,
  kStarbase,
  kRestore,
};

struct CameraObserverRequest {
  CameraTargetKind kind = CameraTargetKind::kRead;
  std::uint32_t target_id = kInvalidObjectId;
  std::uint32_t system_id = kInvalidObjectId;
  CameraState6 pose{};
  bool has_pose = false;
  std::int32_t snappoint = 0;
  bool has_snappoint = false;
  bool focus_follow = false;
  std::string scope;
};

struct CameraReceipt {
  bool ok = false;
  std::string outcome = "rejected";
  std::string detail;
  std::string mode = "read";
  bool saved_player_camera = false;
  bool entered_system = false;
  bool fallback_galaxy_framing = false;
  std::int32_t resolved_selectable_type = kNoFocusType;
  std::uint32_t resolved_selectable_id = kInvalidObjectId;
  CameraSnapshot before{};
  CameraSnapshot after{};
  CameraCoordWire wire{};
};

[[nodiscard]] inline std::int64_t EncodeQ15(float value) noexcept {

  const double scaled = static_cast<double>(value * kCameraCoordFixedScale);
  return static_cast<std::int64_t>(value >= 0.0f ? (scaled + 0.5) : (scaled - 0.5));
}

[[nodiscard]] inline float DecodeQ15(std::int64_t q15) noexcept {

  constexpr float kInvFixedScale = 1.0f / kCameraCoordFixedScale;
  return static_cast<float>(q15) * kInvFixedScale;
}

[[nodiscard]] inline CameraCoordWire EncodeCameraCoordWire(const CameraSnapshot& snap) noexcept {
  return CameraCoordWire{
      EncodeQ15(snap.current.x),
      EncodeQ15(snap.current.y),
      EncodeQ15(snap.current.z),
      EncodeQ15(snap.current.zoom),
      EncodeQ15(snap.current.pitch),
      EncodeQ15(snap.current.yaw),
      snap.current_system_id,
      snap.snappoint,
  };
}

[[nodiscard]] inline CameraState6 DecodeCameraCoordPose(const CameraCoordWire& wire) noexcept {
  return CameraState6{
      DecodeQ15(wire.x_q15),
      DecodeQ15(wire.y_q15),
      DecodeQ15(wire.z_q15),
      DecodeQ15(wire.zoom_q15),
      DecodeQ15(wire.pitch_q15),
      DecodeQ15(wire.yaw_q15),
  };
}

[[nodiscard]] inline std::optional<std::uint8_t> ParseHexNibble(char ch) noexcept {
  if (ch >= '0' && ch <= '9') return static_cast<std::uint8_t>(ch - '0');
  if (ch >= 'a' && ch <= 'f') return static_cast<std::uint8_t>(10 + (ch - 'a'));
  if (ch >= 'A' && ch <= 'F') return static_cast<std::uint8_t>(10 + (ch - 'A'));
  return std::nullopt;
}

[[nodiscard]] inline bool HexPrefixMatches(std::span<const std::uint8_t> actual,
                                           std::string_view expected_hex) noexcept {
  if ((expected_hex.size() & 1U) != 0U || actual.size() < expected_hex.size() / 2U) {
    return false;
  }
  for (std::size_t i = 0; i < expected_hex.size() / 2U; ++i) {
    const auto hi = ParseHexNibble(expected_hex[i * 2U]);
    const auto lo = ParseHexNibble(expected_hex[i * 2U + 1U]);
    if (!hi || !lo) return false;
    const std::uint8_t want = static_cast<std::uint8_t>((*hi << 4U) | *lo);
    if (actual[i] != want) return false;
  }
  return true;
}

inline constexpr std::array<std::pair<std::string_view, CameraFunctionBinding>, 13>
    kAllCameraBindings = {{
        {"CanSee", kFnCanSee},
        {"ResetToGalaxy", kFnResetToGalaxy},
        {"GotoCoordinate", kFnGotoCoordinate},
        {"UpdateInternalCamera", kFnUpdateInternalCamera},
        {"UpdateClipPlanes", kFnUpdateClipPlanes},
        {"CanEnterSystem", kFnCanEnterSystem},
        {"EnterSystem", kFnEnterSystem},
        {"LeaveSystem", kFnLeaveSystem},
        {"AbortObjectFocus", kFnAbortObjectFocus},
        {"FocusObject", kFnFocusObject},
        {"ResolveSelectable", kFnResolveSelectable},
        {"GetSelectableId", kFnGetSelectableId},
        {"CCamera::Update", kFnCcameraUpdate},
    }};

template <class ReadBytesFn>
[[nodiscard]] bool VerifyCameraBindings(std::string_view build_id,
                                        std::uintptr_t module_base,
                                        ReadBytesFn&& read_bytes,
                                        std::string& error) {
  if (build_id != kBuild || module_base == 0U) {
    error = "camera_build_id_mismatch";
    return false;
  }
  std::array<std::uint8_t, 16> buf{};
  for (const auto& [name, binding] : kAllCameraBindings) {
    const std::size_t need = binding.prefix_hex.size() / 2U;
    if (need == 0U || need > buf.size() ||
        !read_bytes(module_base + binding.rva, buf.data(), need) ||
        !HexPrefixMatches(std::span<const std::uint8_t>(buf.data(), need), binding.prefix_hex)) {
      error = "camera_binding_prefix_mismatch:" + std::string(name);
      return false;
    }
  }
  return true;
}

template <class Reader>
[[nodiscard]] std::uintptr_t ResolveDatabaseObject(Reader& reader,
                                                   std::uintptr_t module_base,
                                                   std::uintptr_t db_rva,
                                                   std::uintptr_t null_rva,
                                                   std::size_t id_offset,
                                                   std::uint32_t object_id) {
  if (object_id == kInvalidObjectId) return 0U;
  std::uintptr_t db_ptr = 0U;
  std::uintptr_t null_ptr = 0U;
  if (!reader.Read(module_base + db_rva, db_ptr) || db_ptr == 0U ||
      !reader.Read(module_base + null_rva, null_ptr)) {
    return 0U;
  }
  std::uint32_t capacity = 0U;
  std::uintptr_t slots = 0U;
  if (!reader.Read(db_ptr + 0x20U, capacity) || !reader.Read(db_ptr + 0x18U, slots) ||
      slots == 0U) {
    return 0U;
  }
  const std::uint32_t index = object_id & 0x00ffffffU;
  if (index >= capacity) return 0U;
  std::uintptr_t obj = 0U;
  if (!reader.Read(slots + static_cast<std::size_t>(index) * 16U + 8U, obj) ||
      obj == 0U || obj == null_ptr) {
    return 0U;
  }
  std::uint32_t live_id = kInvalidObjectId;
  if (!reader.Read(obj + id_offset, live_id) || live_id != object_id) {
    return 0U;
  }
  return obj;
}

struct ResolvedSelectable {
  std::int32_t selectable_type = kNoFocusType;
  std::uint32_t resolved_id = kInvalidObjectId;
  std::uintptr_t object_ptr = 0U;
  std::uintptr_t selectable_ptr = 0U;
};

template <class Reader>
[[nodiscard]] bool ResolveTargetSelectable(Reader& reader,
                                           std::uintptr_t module_base,
                                           CameraTargetKind kind,
                                           std::uint32_t target_id,
                                           ResolvedSelectable& out,
                                           std::string& error) {
  out = {};
  std::int32_t sel_type = kNoFocusType;
  std::uint32_t lookup_id = target_id;

  if (kind == CameraTargetKind::kSystem) {
    sel_type = kSelectableGalacticObject;
  } else if (kind == CameraTargetKind::kPlanet) {
    sel_type = kSelectablePlanet;
  } else if (kind == CameraTargetKind::kFleet) {
    sel_type = kSelectableFleet;
  } else if (kind == CameraTargetKind::kShip) {
    sel_type = kSelectableShip;
  } else if (kind == CameraTargetKind::kStarbase) {

    const std::uintptr_t sb_obj = ResolveDatabaseObject(
        reader, module_base, kStarbaseDatabaseRva, kStarbaseNullRva, kStarbaseIdOffset, target_id);
    if (sb_obj == 0U) {
      error = "camera_starbase_not_found";
      return false;
    }
    std::uint32_t station_ship_id = kInvalidObjectId;
    if (!reader.Read(sb_obj + kStarbaseStationShipRefOffset, station_ship_id) ||
        station_ship_id == kInvalidObjectId) {
      error = "camera_starbase_station_ship_missing";
      return false;
    }
    sel_type = kSelectableShip;
    lookup_id = station_ship_id;
  } else {
    error = "camera_target_not_selectable";
    return false;
  }

  const auto& row = kSelectables[static_cast<std::size_t>(sel_type)];
  const std::uintptr_t obj = ResolveDatabaseObject(
      reader, module_base, row.database_rva, row.null_rva, row.id_offset, lookup_id);
  if (obj == 0U) {
    error = "camera_target_object_not_found";
    return false;
  }
  out.selectable_type = sel_type;
  out.resolved_id = lookup_id;
  out.object_ptr = obj;
  out.selectable_ptr = obj + row.selectable_offset;
  return true;
}

template <class Reader>
[[nodiscard]] bool ReadCameraSnapshot(Reader& reader,
                                      std::uintptr_t module_base,
                                      std::uintptr_t expected_idler_vtable_rva,
                                      std::uintptr_t& out_idler,
                                      CameraSnapshot& out,
                                      std::string& error) {
  out = {};
  out_idler = 0U;
  std::uintptr_t idler = 0U;
  if (!reader.Read(module_base + kCurrentInGameIdlerRva, idler) || idler == 0U) {
    error = "camera_ingame_idler_unavailable";
    return false;
  }
  if (expected_idler_vtable_rva != 0U) {
    std::uintptr_t vtable = 0U;
    if (!reader.Read(idler, vtable) || vtable != module_base + expected_idler_vtable_rva) {
      error = "camera_ingame_idler_vtable_mismatch";
      return false;
    }
  }
  const std::uintptr_t cam = idler + kIdlerCameraOffset;
  std::uint8_t dragging = 0U;
  if (!reader.Read(cam + kStateCurrentOffset, out.current) ||
      !reader.Read(cam + kStateTargetOffset, out.target) ||
      !reader.Read(cam + kCCameraPositionOffset, out.eye_pos) ||
      !reader.Read(cam + kCCameraLookAtOffset, out.look_at) ||
      !reader.Read(cam + kCCameraNearPlaneOffset, out.near_plane) ||
      !reader.Read(cam + kCCameraFarPlaneOffset, out.far_plane) ||
      !reader.Read(cam + kSnapPointOffset, out.snappoint) ||
      !reader.Read(cam + kIsDraggingOffset, dragging) ||
      !reader.Read(cam + kPendingSystemOffset, out.pending_system_id) ||
      !reader.Read(cam + kCurrentSystemOffset, out.current_system_id) ||
      !reader.Read(cam + kLastSystemOffset, out.last_system_id) ||
      !reader.Read(cam + kFocusTypeOffset, out.focus_type) ||
      !reader.Read(cam + kFocusIdOffset, out.focus_id)) {
    error = "camera_state_read_failed";
    return false;
  }
  out.is_dragging = dragging != 0U;
  out.valid = true;
  out_idler = idler;
  return true;
}

[[nodiscard]] inline bool IsFinitePose(const CameraState6& p) noexcept {
  return std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z) &&
         std::isfinite(p.zoom) && std::isfinite(p.pitch) && std::isfinite(p.yaw) &&
         p.zoom > 0.0f;
}

template <class Ops>
[[nodiscard]] CameraReceipt ApplyObserverCamera(Ops& ops,
                                                SavedPlayerCamera& saved,
                                                const CameraObserverRequest& req) {
  CameraReceipt receipt{};
  std::string error;
  if (!ops.VerifyBindings(error)) {
    receipt.detail = std::move(error);
    return receipt;
  }

  std::uintptr_t idler = 0U;
  if (!ReadCameraSnapshot(ops.reader(), ops.module_base(), ops.idler_vtable_rva(),
                          idler, receipt.before, error)) {
    receipt.detail = std::move(error);
    return receipt;
  }
  if (saved.captured && (saved.idler_address != idler || saved.scope != req.scope)) {

    saved = {};
  }
  const std::uintptr_t cam = idler + kIdlerCameraOffset;

  receipt.before.is_dragging |= ops.InputActive(cam);
  if (req.kind == CameraTargetKind::kRead) {
    receipt.ok = true;
    receipt.outcome = "confirmed";
    receipt.mode = "read";
    receipt.detail = "camera_state_read";
    receipt.after = receipt.before;
    receipt.wire = EncodeCameraCoordWire(receipt.after);
    receipt.saved_player_camera = saved.captured;
    return receipt;
  }

  const auto& current = receipt.before;
  if (current.is_dragging) {
    saved = {};
    receipt.detail = "camera_user_dragging";
    return receipt;
  }
  if (ops.CameraLocked(cam) || current.pending_system_id != kInvalidObjectId) {
    receipt.detail = "camera_busy";
    return receipt;
  }
  if (saved.captured) {
    const auto& last = saved.last;

    const bool changed = last.focus_type != current.focus_type || last.focus_id != current.focus_id ||
        last.snappoint != current.snappoint ||
        std::abs(current.target.yaw - last.target.yaw) > 0.001f ||
        std::abs(current.target.pitch - last.target.pitch) > 0.001f ||
        (!last.has_focus() && (current.current_system_id != last.current_system_id ||
          std::abs(current.target.x - last.target.x) > 0.01f ||
          std::abs(current.target.z - last.target.z) > 0.01f));
    if (changed) {
      saved = {};
      receipt.detail = "camera_preempted";
      return receipt;
    }
  }

  if (req.kind == CameraTargetKind::kRestore) {
    if (!saved.captured) {
      receipt.detail = "camera_no_saved_state";
      return receipt;
    }
    const auto& restore = saved.snapshot;
    ResolvedSelectable sys{};
    if (restore.in_system() && (!ResolveTargetSelectable(ops.reader(), ops.module_base(),
        CameraTargetKind::kSystem, restore.current_system_id, sys, error) ||
        !ops.CanEnterSystem(cam, sys.object_ptr))) {
      receipt.detail = "camera_restore_system_unavailable";
      return receipt;
    }
    ops.AbortObjectFocus(cam);
    if (current.current_system_id != restore.current_system_id) {
      ops.ResetToGalaxy(cam);
      if (restore.in_system()) ops.EnterSystem(cam, sys.object_ptr);
    }
    bool lost = false;
    if (restore.has_focus()) {
      const auto& row = kSelectables[static_cast<std::size_t>(restore.focus_type)];
      const auto obj = ResolveDatabaseObject(ops.reader(), ops.module_base(), row.database_rva,
                                             row.null_rva, row.id_offset, restore.focus_id);
      const auto ptr = obj + row.selectable_offset;
      if (obj && ops.Visible(restore.focus_type, obj, ptr) && ops.SystemOf(ptr) == restore.current_system_id) {
        ops.FocusObject(cam, ptr);
      } else {
        lost = true;
      }
    }
    ops.WriteCameraPose(cam, restore.current, restore.target, restore.snappoint, restore.last_system_id);
    ops.UpdateInternalCamera(cam);
    ops.UpdateClipPlanes(cam);
    receipt.mode = "restore";
    if (!ReadCameraSnapshot(ops.reader(), ops.module_base(), ops.idler_vtable_rva(),
                            idler, receipt.after, error)) {
      receipt.detail = error;
      return receipt;
    }
    receipt.ok = receipt.after.current_system_id == restore.current_system_id;
    receipt.outcome = receipt.ok ? "confirmed" : "rejected";
    receipt.detail = !receipt.ok ? "camera_restore_failed" :
        lost ? "camera_pose_restored_focus_lost" : "camera_player_restored";
    if (receipt.ok) saved = {};
    receipt.wire = EncodeCameraCoordWire(receipt.after);
    return receipt;
  }

  if (req.has_pose && !IsFinitePose(req.pose)) {
    receipt.detail = "camera_invalid_pose";
    return receipt;
  }

  auto ensure_saved = [&]() {
    if (!saved.captured) {
      saved.captured = true;
      saved.idler_address = idler;
      saved.scope = req.scope;
      saved.snapshot = receipt.before;
    }
  };

  if (req.kind == CameraTargetKind::kWorldCoord) {
    if (!req.has_pose) {
      receipt.detail = "camera_world_coord_requires_pose";
      return receipt;
    }
    ResolvedSelectable sys{};
    if (req.system_id != kInvalidObjectId) {
      if (!ResolveTargetSelectable(ops.reader(), ops.module_base(), CameraTargetKind::kSystem,
                                   req.system_id, sys, error)) {
        receipt.detail = std::move(error);
        return receipt;
      }
      receipt.resolved_selectable_type = sys.selectable_type;
      receipt.resolved_selectable_id = sys.resolved_id;
      if (receipt.before.current_system_id != req.system_id &&
          !ops.CanEnterSystem(cam, sys.object_ptr)) {
        receipt.detail = "camera_system_not_enterable";
        return receipt;
      }
    }
    ensure_saved();
    ops.AbortObjectFocus(cam);
    if (req.system_id == kInvalidObjectId) {
      if (receipt.before.current_system_id != kInvalidObjectId) {
        ops.ResetToGalaxy(cam);
      }
    } else if (receipt.before.current_system_id != req.system_id) {
      ops.ResetToGalaxy(cam);
      ops.EnterSystem(cam, sys.object_ptr);
      receipt.entered_system = true;
    }
    ops.WriteCameraPose(cam, req.pose, req.pose,
                        req.has_snappoint ? std::optional<std::int32_t>{req.snappoint}
                                          : std::nullopt,
                        std::nullopt);
    ops.UpdateInternalCamera(cam);
    ops.UpdateClipPlanes(cam);
    receipt.mode = "world_coord";
  } else {
    ResolvedSelectable sel{};
    if (!ResolveTargetSelectable(ops.reader(), ops.module_base(), req.kind, req.target_id, sel, error)) {
      receipt.detail = error;
      return receipt;
    }
    const bool system = req.kind == CameraTargetKind::kSystem;
    if (!system && !ops.Visible(sel.selectable_type, sel.object_ptr, sel.selectable_ptr)) {
      receipt.detail = "camera_target_not_visible";
      return receipt;
    }
    const auto sid = system ? req.target_id : ops.SystemOf(sel.selectable_ptr);
    ResolvedSelectable sys{};
    if (sid != kInvalidObjectId && (!ResolveTargetSelectable(ops.reader(), ops.module_base(),
        CameraTargetKind::kSystem, sid, sys, error) || !ops.CanEnterSystem(cam, sys.object_ptr))) {
      receipt.detail = "camera_system_not_enterable";
      return receipt;
    }
    if (!system && sid == kInvalidObjectId) {
      receipt.detail = "camera_target_in_transit";
      return receipt;
    }
    const Vec3f pos = system ? Vec3f{} : ops.Position(sel.selectable_ptr);
    ensure_saved();
    receipt.resolved_selectable_type = sel.selectable_type;
    receipt.resolved_selectable_id = sel.resolved_id;
    ops.AbortObjectFocus(cam);
    if (current.current_system_id != sid) {
      ops.ResetToGalaxy(cam);
      if (sid != kInvalidObjectId) ops.EnterSystem(cam, sys.object_ptr);
    }
    receipt.entered_system = sid != kInvalidObjectId;
    CameraState6 pose{};
    if (!ops.reader().Read(cam + kStateCurrentOffset, pose)) {
      receipt.detail = "camera_state_read_failed";
      return receipt;
    }
    pose.x = pos.x;
    pose.y = req.focus_follow ? pos.y : 0.0f;
    pose.z = pos.z;
    ops.WriteCameraPose(cam, pose, pose, std::nullopt, std::nullopt);
    if (req.focus_follow && !system) ops.FocusObject(cam, sel.selectable_ptr);
    ops.UpdateInternalCamera(cam);
    ops.UpdateClipPlanes(cam);
    receipt.mode = system ? "system" : req.kind == CameraTargetKind::kPlanet ? "planet" :
        req.kind == CameraTargetKind::kFleet ? "fleet" : req.kind == CameraTargetKind::kStarbase ? "starbase" : "ship";
  }

  if (!ReadCameraSnapshot(ops.reader(), ops.module_base(), ops.idler_vtable_rva(),
                          idler, receipt.after, error)) {
    receipt.detail = std::move(error);
    return receipt;
  }
  saved.last = receipt.after;
  if (req.focus_follow && (receipt.after.focus_type != receipt.resolved_selectable_type ||
                           receipt.after.focus_id != receipt.resolved_selectable_id)) {
    receipt.detail = "camera_focus_unbound";
    return receipt;
  }
  receipt.ok = true;
  receipt.outcome = "confirmed";
  receipt.detail = "camera_observer_accepted";
  receipt.saved_player_camera = saved.captured;
  receipt.wire = EncodeCameraCoordWire(receipt.after);
  return receipt;
}

}
