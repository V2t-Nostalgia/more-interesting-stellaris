// SPDX-License-Identifier: MPL-2.0
#include "iag_native_runtime/game_api.h"

#include <algorithm>
#include <cstring>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace iag::native_runtime {
namespace {

using GetLocalObservedFn = const void* (*)(const void*);
using CommandMethodFn = bool (*)(void*, void*);
using CommandDestructorFn = void (*)(void*);
}

GameApi::GameApi(std::uintptr_t module_base, const BuildProfile& profile)
    : module_base_(module_base), profile_(profile) {}

const BuildProfile& GameApi::profile() const noexcept { return profile_; }

std::uintptr_t GameApi::Address(std::uintptr_t offset) const noexcept {
  return module_base_ + offset;
}

bool GameApi::ReadGlobalPointer(MemoryReader& memory, std::uintptr_t rva,
                                const void*& value) const noexcept {
  if (!rva || rva > (std::numeric_limits<std::uintptr_t>::max)() - module_base_) return false;
  const auto address = Address(rva);
  if (profile_.core.image_size &&
      (rva >= profile_.core.image_size || sizeof(value) > profile_.core.image_size - rva)) return false;
  return memory.Copy(address, &value, sizeof(value));
}

const void* GameApi::GlobalPointer(std::uintptr_t rva) const noexcept {
  MemoryReader memory;
  const void* result = nullptr;
  return ReadGlobalPointer(memory, rva, result) ? result : nullptr;
}

bool GameApi::IsModulePointer(const void* value) const noexcept {
  if (!value) return false;
  if (profile_.core.image_size == 0U) {
    return value != nullptr;
  }
  const auto address = reinterpret_cast<std::uintptr_t>(value);
  return address >= module_base_ &&
         address < module_base_ + profile_.core.image_size;
}

bool GameApi::IsTextPointer(const void* value) const noexcept {
  if (profile_.core.text_size == 0U) {
    return value != nullptr;
  }
  const auto address = reinterpret_cast<std::uintptr_t>(value);
  return address >= module_base_ + profile_.core.text_rva &&
         address < module_base_ + profile_.core.text_rva +
                       profile_.core.text_size;
}

bool GameApi::VerifyAnchor(const FunctionAnchor& anchor) const noexcept {
  const auto& core = profile_.core;
  if (!anchor.prefix || !anchor.prefix_size || !anchor.offset ||
      anchor.offset >= core.image_size || anchor.prefix_size > core.image_size - anchor.offset ||
      anchor.offset < core.text_rva || anchor.offset - core.text_rva >= core.text_size ||
      anchor.prefix_size > core.text_size - (anchor.offset - core.text_rva)) return false;

  MemoryReader memory(true);
  unsigned char bytes[sizeof(std::uintptr_t)];
  for (std::size_t i = 0; i < anchor.prefix_size;) {
    const auto size = std::min(sizeof(bytes), anchor.prefix_size - i);
    if (!memory.Copy(Address(anchor.offset + i), bytes, size) ||
        std::memcmp(bytes, anchor.prefix + i, size)) return false;
    i += size;
  }
  return true;
}

bool GameApi::VerifySessionAnchors() const noexcept {
  const auto& s = profile_.session;
  return s.idle.offset == profile_.core.game_idler_idle &&
         s.get_local_observed.offset == profile_.core.get_local_observed &&
         VerifyAnchor(s.idle) && VerifyAnchor(s.get_local_observed) && VerifyAnchor(s.get_local_player);
}

bool GameApi::VerifyMoveCommand() const noexcept {
  const auto& m = profile_.move_fleet;
  return VerifyAnchor(m.command_is_valid) && VerifyAnchor(m.get_token) &&
         VerifyAnchor(m.clone_command) && VerifyAnchor(profile_.session.post_command);
}

const void* GameApi::LocalObservedCountry() const noexcept {
  if (profile_.core.current_game_state == 0U ||
      profile_.core.get_local_observed == 0U) {
    return nullptr;
  }
  const void* game_state = CurrentGameState();
  if (game_state == nullptr) {
    return nullptr;
  }
  return FunctionAt<GetLocalObservedFn>(profile_.core.get_local_observed)(
      game_state);
}

std::uint32_t GameApi::CountryId(const void* country) const noexcept {
  std::uint32_t id = UINT32_MAX;
  MemoryReader memory;
  return memory.Read(country, profile_.core.country_id_offset, id) ? id : UINT32_MAX;
}

std::optional<std::uint32_t> GameApi::FleetControllerRef(
    const void* fleet) const noexcept {
  if (fleet != nullptr && profile_.platform_id != nullptr &&
      profile_.platform_id == std::string_view{"windows-x64"} &&
      profile_.move_fleet.fleet_get_controller_ref.offset != 0U) {

    if (!VerifyAnchor(profile_.move_fleet.fleet_get_controller_ref)) return std::nullopt;
    std::uint32_t controller = UINT32_MAX;
    std::memcpy(&controller, static_cast<const unsigned char*>(fleet) + 0x448,
                sizeof(controller));
    return controller == UINT32_MAX ? std::nullopt
                                   : std::optional<std::uint32_t>{controller};
  }
  return std::nullopt;
}

const void* GameApi::ResolvePdxObject(
    const ObjectDatabaseProfile& database_profile,
    std::uint32_t object_id) const noexcept {
  MemoryReader memory(true);
  const void* null_object = nullptr;
  const void* database = nullptr;
  const void* entries = nullptr;
  const void* object = nullptr;
  const auto index = object_id & 0x00ffffffU;
  std::uint32_t count = 0, actual = UINT32_MAX;
  if (!ReadGlobalPointer(memory, database_profile.null_object_instance, null_object) ||
      !ReadGlobalPointer(memory, database_profile.database_instance, database) ||
      !memory.Read(database, 0x20U, count) || index >= count ||
      !memory.Read(database, 0x18U, entries) ||
      !memory.Read(entries, index * 0x10U + 8U, object) || object == null_object ||
      !memory.Read(object, database_profile.object_id_offset, actual) || actual != object_id)
    return nullptr;
  return object;
}

std::optional<std::uint32_t> GameApi::ReferenceForPdxObject(
    const ObjectDatabaseProfile& database, const void* object) const noexcept {
  MemoryReader memory;
  const void* sentinel = nullptr;
  if (!GlobalPointer(database.database_instance) ||
      !ReadGlobalPointer(memory, database.null_object_instance, sentinel)) return std::nullopt;
  if (!object || object == sentinel) return UINT32_MAX;
  std::uint32_t reference = UINT32_MAX;
  if (!memory.Read(object, database.object_id_offset, reference) ||
      reference == UINT32_MAX || ResolvePdxObject(database, reference) != object) return std::nullopt;
  return reference;
}

const void* GameApi::CurrentGameState() const noexcept {
  return GlobalPointer(profile_.core.current_game_state);
}

bool GameApi::IsCommandValid(void* command) const noexcept {
  if (command == nullptr) {
    return false;
  }
  const auto* vtable = *reinterpret_cast<void* const* const*>(command);
  if (vtable == nullptr) {
    return false;
  }
  const std::size_t index =
      profile_.serialized_command.command_is_valid_vtable_offset /
      sizeof(void*);
  const void* method = vtable[index];
  if (!IsTextPointer(method)) {
    return false;
  }
  return reinterpret_cast<CommandMethodFn>(const_cast<void*>(method))(
      command, nullptr);
}

void GameApi::DestroyCommand(void* command) const noexcept {
  if (command == nullptr) {
    return;
  }
  const auto* vtable = *reinterpret_cast<void* const* const*>(command);
  if (vtable == nullptr) {
    return;
  }
  const std::size_t index =
      profile_.serialized_command.command_deleting_destructor_vtable_offset /
      sizeof(void*);
  const void* method = vtable[index];
  if (!IsTextPointer(method)) {
    return;
  }
  if (profile_.platform_id != nullptr && std::string_view(profile_.platform_id) == "windows-x64") {
    reinterpret_cast<void* (*)(void*, unsigned int)>(const_cast<void*>(method))(command, 1U);
    return;
  }
  reinterpret_cast<CommandDestructorFn>(const_cast<void*>(method))(command);
}

}
