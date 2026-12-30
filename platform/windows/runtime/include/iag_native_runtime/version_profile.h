// SPDX-License-Identifier: MPL-2.0
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>

namespace iag::native_runtime {

struct FunctionAnchor {
  const char* name;
  std::uintptr_t offset;
  const unsigned char* prefix;
  std::size_t prefix_size;
};

struct ObjectDatabaseProfile {
  std::uintptr_t database_instance;
  std::uintptr_t null_object_instance;
  std::size_t object_id_offset;
};

struct StaticDefinitionDatabaseProfile {
  std::uintptr_t database_instance;
  std::uintptr_t null_object_instance;
  std::size_t objects_data_offset;
  std::size_t objects_count_offset;
  std::size_t object_key_offset;
  std::size_t disabled_flag_offset = 0;
  std::optional<std::size_t> object_id_offset = std::nullopt;
  bool operator==(const StaticDefinitionDatabaseProfile&) const = default;
};

// Private Windows ABI shared by mis_native and mis_helm. Reserved bytes
// retain the original C++ member layout without shipping unrelated bindings.
struct CoreBindings {
  std::uintptr_t game_idler_idle;
  std::uintptr_t current_game_state;
  std::uintptr_t get_local_observed;
  std::size_t country_id_offset;
  std::byte reserved1[8]{};
  std::uint32_t pe_timestamp;
  std::size_t image_size;
  std::size_t text_rva;
  std::size_t text_size;
};

struct MoveFleetBindings {
  std::size_t command_size;
  std::size_t celestial_coordinate_size;
  std::byte reserved1[8]{};
  FunctionAnchor command_is_valid;
  FunctionAnchor calculate_ftl_point_with;
  FunctionAnchor fleet_get_controller_ref;
  std::byte reserved2[24]{};
  ObjectDatabaseProfile fleets;
  ObjectDatabaseProfile galactic_objects;
  std::uintptr_t command_vtable;
  FunctionAnchor clone_command;
  FunctionAnchor get_token;
  std::uintptr_t celestial_coordinate_vtable;
  std::size_t fleet_coordinate_provider_offset;
  std::size_t fleet_executing_order_offset;
  std::size_t order_type_offset;
  std::uint32_t move_order_type;
  std::uintptr_t move_order_vtable;
  std::size_t order_serial_offset;
  std::size_t order_destination_system_offset;
};

struct DiplomaticActionBindings {
  std::byte reserved1[56]{};
  ObjectDatabaseProfile countries;
  std::byte reserved2[288]{};
};

struct SerializedCommandBindings {
  std::byte reserved1[16]{};
  std::size_t command_is_valid_vtable_offset;
  std::size_t command_deleting_destructor_vtable_offset;
};

struct ProducerQueryBindings {
  std::byte reserved1[232]{};
  std::uintptr_t current_in_game_idler = 0;
  std::uintptr_t in_game_idler_vtable = 0;
  std::byte reserved2[104]{};
};

struct SessionBindings {
  FunctionAnchor idle{};
  FunctionAnchor get_local_observed{};
  FunctionAnchor post_command{};
  std::byte reserved1[32]{};
  FunctionAnchor get_local_player{};
  std::byte reserved2[96]{};
};

struct NavigationBindings {
  std::byte reserved1[984]{};
  std::size_t windows_fleet_owner_ref_offset = 0;
};

struct BuildProfile {
  const char* platform_id;
  const char* game_version;
  const char* build_id;
  CoreBindings core;
  std::byte reserved1[112]{};
  MoveFleetBindings move_fleet;
  std::byte reserved2[384]{};
  DiplomaticActionBindings diplomatic_action;
  std::byte reserved3[1120]{};
  SerializedCommandBindings serialized_command;
  std::byte reserved4[8]{};
  ProducerQueryBindings producer_queries{};
  std::byte reserved5[112]{};
  SessionBindings session{};
  std::byte reserved6[128]{};
  NavigationBindings navigation{};
  std::byte reserved7[1584]{};
};

const BuildProfile& ActiveStellarisProfile();

}
