// SPDX-License-Identifier: MPL-2.0
#pragma once

#include <array>
#include <cstdint>
#include <memory>
#include <mutex>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "iag_native_runtime/memory_reader.h"
#include "iag_native_runtime/version_profile.h"

namespace iag::native_runtime {

struct DefinitionEntry {
  const void* object;
  std::string key;
};

struct ReadCriterion {
  std::string_view state = "not_checked";
  std::string_view reason;
  std::size_t checked = 0;
};

struct ObjectDatabaseCheck {
  std::string name;
  std::optional<std::uint32_t> count;
  std::size_t occupied = 0;
  std::optional<std::size_t> failing_index;
  std::string_view reason;
  ReadCriterion module_vtables;
  ReadCriterion slot_ids;
};

struct DefinitionTable {
  StaticDefinitionDatabaseProfile layout;
  std::string name;
  std::optional<std::uint32_t> expected_count;
  std::size_t expected_key_count = 0;
  std::string missing_key;
  std::optional<std::int32_t> count;
  std::optional<std::size_t> failing_index;
  std::string_view reason;
  std::vector<DefinitionEntry> entries;
  const void* null_object = nullptr;
  const void* database = nullptr;
  const void* data = nullptr;
  std::array<ReadCriterion, 9> checks{};
  std::size_t element_vtable_count = 0;

  [[nodiscard]] bool qualified() const noexcept { return reason.empty(); }
};

struct DefinitionExpectedCount {
  std::string name;
  std::optional<std::uint32_t> count;
  std::vector<std::string> keys{};
};

class GameApi {
 public:
  GameApi(std::uintptr_t module_base, const BuildProfile& profile);

  [[nodiscard]] const BuildProfile& profile() const noexcept;
  [[nodiscard]] std::uintptr_t Address(std::uintptr_t offset) const noexcept;
  [[nodiscard]] bool IsModulePointer(const void* value) const noexcept;
  [[nodiscard]] bool IsTextPointer(const void* value) const noexcept;
  [[nodiscard]] bool ReadGlobalPointer(
      MemoryReader& memory, std::uintptr_t rva, const void*& value) const noexcept;
  [[nodiscard]] const void* GlobalPointer(std::uintptr_t rva) const noexcept;

  template <typename Function>
  [[nodiscard]] Function FunctionAt(std::uintptr_t offset) const noexcept {
    return reinterpret_cast<Function>(Address(offset));
  }

  [[nodiscard]] bool VerifyAnchor(const FunctionAnchor& anchor) const noexcept;
  [[nodiscard]] bool VerifySessionAnchors() const noexcept;
  [[nodiscard]] bool VerifyMoveCommand() const noexcept;
  [[nodiscard]] const void* CurrentGameState() const noexcept;
  [[nodiscard]] const void* LocalObservedCountry() const noexcept;
  [[nodiscard]] std::uint32_t CountryId(const void* country) const noexcept;
  [[nodiscard]] std::optional<std::uint32_t> FleetControllerRef(
      const void* fleet) const noexcept;
  [[nodiscard]] const void* ResolvePdxObject(
      const ObjectDatabaseProfile& database,
      std::uint32_t object_id) const noexcept;
  [[nodiscard]] std::optional<std::uint32_t> ReferenceForPdxObject(
      const ObjectDatabaseProfile& database, const void* object) const noexcept;
  [[nodiscard]] bool IsCommandValid(void* command) const noexcept;
  void DestroyCommand(void* command) const noexcept;

 private:
  std::uintptr_t module_base_;
  const BuildProfile& profile_;
  mutable std::mutex definition_mutex_;
  std::vector<std::shared_ptr<const DefinitionTable>> definition_tables_;
  std::vector<ObjectDatabaseCheck> object_database_checks_;
  std::span<const DefinitionExpectedCount> expected_counts_;
  bool definition_selfcheck_finished_ = false;
};

}
