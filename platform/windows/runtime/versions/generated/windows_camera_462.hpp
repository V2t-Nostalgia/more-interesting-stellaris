// SPDX-License-Identifier: MPL-2.0
#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>
namespace iag::native_runtime::camera_462 {
inline constexpr std::string_view kBuild = "sha256:acacab222b23eac42b350ce6f0eb951b036cde3c6f282625dee33b2b3e710f38";
inline constexpr std::uintptr_t kCurrentInGameIdlerRva = 0x335a3d8U;
inline constexpr std::size_t kIdlerCameraOffset = 0x218U;
inline constexpr std::size_t kCCameraPositionOffset = 0x180U;
inline constexpr std::size_t kCCameraLookAtOffset = 0x18cU;
inline constexpr std::size_t kCCameraNearPlaneOffset = 0x1acU;
inline constexpr std::size_t kCCameraFarPlaneOffset = 0x1b0U;
inline constexpr std::size_t kStateCurrentOffset = 0x218U;
inline constexpr std::size_t kStateTargetOffset = 0x230U;
inline constexpr std::size_t kSnapPointOffset = 0x24cU;
inline constexpr std::uintptr_t kGlobalLock = 0x339a6a4U;
inline constexpr std::uintptr_t kSearchCombat = kGlobalLock + 1U;
inline constexpr std::size_t kLockOffset = 0x248U;
inline constexpr std::size_t kDragOffset = 0x250U;
inline constexpr std::size_t kShipSpatialFleetOffset = 0xa18U;
inline constexpr std::size_t kIsDraggingOffset = 0x26cU;
inline constexpr std::size_t kPendingSystemOffset = 0x270U;
inline constexpr std::size_t kCurrentSystemOffset = 0x274U;
inline constexpr std::size_t kLastSystemOffset = 0x278U;
inline constexpr std::size_t kFocusTypeOffset = 0x288U;
inline constexpr std::size_t kFocusIdOffset = 0x28cU;
inline constexpr float kCameraCoordFixedScale = 32768.0f;
struct CameraFunctionBinding {
  std::uintptr_t rva;
  std::string_view prefix_hex;
};
inline constexpr CameraFunctionBinding kFnCanSee = {0x7e71c0U, "48895c24084889742410448844241857"};
inline constexpr CameraFunctionBinding kFnResetToGalaxy = {0x1067fa0U, "48895c2408574883ec2048c781740200"};
inline constexpr CameraFunctionBinding kFnGotoCoordinate = {0x106b550U, "48895c240848897c241055488bec4883"};
inline constexpr CameraFunctionBinding kFnUpdateInternalCamera = {0x1068070U, "48895c2408574883ec308b8118020000"};
inline constexpr CameraFunctionBinding kFnUpdateClipPlanes = {0x1068140U, "48895c2408574883ec40488bf9488d54"};
inline constexpr CameraFunctionBinding kFnCanEnterSystem = {0x106a840U, "40534883ec20488b058bfb2e02488bda"};
inline constexpr CameraFunctionBinding kFnEnterSystem = {0x106a8d0U, "48895c2408574883ec204c8b05b7fa2e"};
inline constexpr CameraFunctionBinding kFnLeaveSystem = {0x106b270U, "48895c2408574883ec30488b1517f12e"};
inline constexpr CameraFunctionBinding kFnAbortObjectFocus = {0x1069d30U, "4883ec0883b9880200000a488bd10f84"};
inline constexpr CameraFunctionBinding kFnFocusObject = {0x106b8c0U, "48895c2410488974241848897c242055"};
inline constexpr CameraFunctionBinding kFnResolveSelectable = {0x92ef70U, "83f9090f87c90200004863c14c8d057d"};
inline constexpr CameraFunctionBinding kFnGetSelectableId = {0x92ef00U, "4863410883f809772c4c8d05f0106dff"};
inline constexpr CameraFunctionBinding kFnCcameraUpdate = {0x1d1a460U, "48895c2408488974241048897c241855"};
struct SelectableTypeProfile {
  std::int32_t selectable_type;
  std::string_view class_name;
  std::uintptr_t database_rva;
  std::uintptr_t null_rva;
  std::size_t id_offset;
  std::size_t selectable_offset;
};
inline constexpr std::array<SelectableTypeProfile, 10> kSelectables = {{
  {0, "CShip", 0x335a1c8U, 0x33587a8U, 0x18U, 0x40U},
  {1, "CAmbientObject", 0x335a288U, 0x3358c60U, 0x8U, 0x28U},
  {2, "CPlanet", 0x335a360U, 0x3357ec0U, 0x18U, 0x20U},
  {3, "CFleet", 0x3357ba0U, 0x3358130U, 0x30U, 0x38U},
  {4, "CGalacticObject", 0x335a398U, 0x3359b80U, 0x8U, 0x28U},
  {5, "CDebris", 0x335a258U, 0x3358ae8U, 0x20U, 0x28U},
  {6, "CMegaStructure", 0x335a1f0U, 0x3358f30U, 0x8U, 0x38U},
  {7, "CNaturalWormhole", 0x335a2a8U, 0x3359098U, 0x8U, 0x28U},
  {8, "COrbitalLine", 0x335a130U, 0x33590b0U, 0x8U, 0x18U},
  {9, "CAstralRift", 0x335a220U, 0x3359428U, 0x8U, 0x70U},
}};
inline constexpr std::uintptr_t kStarbaseDatabaseRva = 0x335a1f8U;
inline constexpr std::uintptr_t kStarbaseNullRva = 0x3358fd8U;
inline constexpr std::size_t kStarbaseIdOffset = 0x8U;
inline constexpr std::size_t kStarbaseStationShipRefOffset = 0x98U;
}
