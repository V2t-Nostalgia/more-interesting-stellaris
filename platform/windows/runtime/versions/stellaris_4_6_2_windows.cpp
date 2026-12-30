// SPDX-License-Identifier: MPL-2.0
#include "iag_native_runtime/version_profile.h"

#if defined(_WIN32)

#include <array>

namespace iag::native_runtime {
namespace {

constexpr std::array<unsigned char, 14> kGameIdlerIdlePrefix = {
    0x48, 0x8b, 0xc4, 0x88, 0x50, 0x10, 0x55, 0x53,
    0x56, 0x57, 0x41, 0x54, 0x41, 0x55,
};
constexpr std::array<unsigned char, 16> kPostCommandPrefix = {
    0x48, 0x89, 0x5c, 0x24, 0x08, 0x48, 0x89, 0x6c,
    0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x18, 0x57,
};
constexpr std::array<unsigned char, 16> kMoveIsValidPrefix = {
    0x48, 0x89, 0x5c, 0x24, 0x08, 0x48, 0x89, 0x74,
    0x24, 0x10, 0x57, 0x48, 0x83, 0xec, 0x20, 0x48,
};
constexpr std::array<unsigned char, 16> kCalcFtlPrefix = {
    0x48, 0x89, 0x5c, 0x24, 0x08, 0x48, 0x89, 0x6c,
    0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x18, 0x57,
};

constexpr std::array<unsigned char, 16> kMoveClonePrefix = {
    0x40, 0x53, 0x48, 0x83, 0xec, 0x20, 0x48, 0x8b,
    0xd9, 0xb9, 0x58, 0x00, 0x00, 0x00, 0xe8, 0xed,
};
constexpr std::array<unsigned char, 12> kFleetControllerPrefix = {
    0x8b, 0x81, 0x48, 0x04, 0x00, 0x00, 0x89, 0x02, 0x48, 0x8b, 0xc2, 0xc3,
};
constexpr std::array<unsigned char, 6> kMoveTokenPrefix = {
    0xb8, 0x7b, 0x2c, 0x00, 0x00, 0xc3,
};
constexpr std::array<unsigned char, 14> kGetLocalObservedPrefix = {
    0x40, 0x53, 0x48, 0x83, 0xec, 0x20, 0x48, 0x8b,
    0xd9, 0xe8, 0x82, 0x54, 0xfe, 0xff,
};
constexpr std::array<unsigned char, 16> kGetLocalPlayerPrefix = {
    0x48, 0x83, 0xec, 0x28, 0xe8, 0x07, 0x54, 0xfe,
    0xff, 0x4c, 0x8b, 0x05, 0x18, 0x6a, 0x05, 0x03,
};
const BuildProfile kProfile = {
    .platform_id = "windows-x64",
    .game_version = "Stellaris 4.6.2, Steam build 27144646",
    .build_id = "sha256:acacab222b23eac42b350ce6f0eb951b036cde3c6f282625dee33b2b3e710f38",
    .core = {
        .game_idler_idle = 0x3cfb90,
        .current_game_state = 0x3359b98,
        .get_local_observed = 0x303740,
        .country_id_offset = 0x20,
        .pe_timestamp = 0x6b12a621U,
        .image_size = 0x3a68000U,
        .text_rva = 0x1000,
        .text_size = 0x23fb2e0,
    },

    .move_fleet = {
        .command_size = 0x58,
        .celestial_coordinate_size = 0x28,
        .command_is_valid = {"CFleetFlyToCoordinatesCommand::IsValid", 0xb532b0, kMoveIsValidPrefix.data(), kMoveIsValidPrefix.size()},
        .calculate_ftl_point_with = {"CGalacticObject::CalcFTLPointWith", 0x970a50, kCalcFtlPrefix.data(), kCalcFtlPrefix.size()},
        .fleet_get_controller_ref = {"CFleet::GetControllerRef", 0xd84a70, kFleetControllerPrefix.data(), kFleetControllerPrefix.size()},
        .fleets = {
            .database_instance = 0x3357ba0,
            .null_object_instance = 0x3358130,
            .object_id_offset = 0x30,
        },
        .galactic_objects = {
            .database_instance = 0x335a398,
            .null_object_instance = 0x3359b80,
            .object_id_offset = 0x08,
        },
        .command_vtable = 0x259ce98,
        .clone_command = {"CFleetFlyToCoordinatesCommand::Clone", 0xa2c5a0, kMoveClonePrefix.data(), kMoveClonePrefix.size()},
        .get_token = {"CFleetFlyToCoordinatesCommand::GetToken", 0xa2c670, kMoveTokenPrefix.data(), kMoveTokenPrefix.size()},
        .celestial_coordinate_vtable = 0x2534610,
        .fleet_coordinate_provider_offset = 0x38,
        .fleet_executing_order_offset = 0x2c8,
        .order_type_offset = 0x18,
        .move_order_type = 0x2d0d,
        .move_order_vtable = 0x25b0d30,
        .order_serial_offset = 0x12,
        .order_destination_system_offset = 0x50,
    },

    .diplomatic_action = {
        .countries = {
            .database_instance = 0x335a1e8,
            .null_object_instance = 0x3358118,
            .object_id_offset = 0x20,
        },
    },
    .serialized_command = {
        .command_is_valid_vtable_offset = 0x40,
        .command_deleting_destructor_vtable_offset = 0x0,
    },
    .producer_queries = {
        .current_in_game_idler = 0x335a3d8,
        .in_game_idler_vtable = 0x259dca0,
    },
    .session = {
        .idle = {"CGameIdler::Idle", 0x3cfb90, kGameIdlerIdlePrefix.data(), kGameIdlerIdlePrefix.size()},
        .get_local_observed = {"CGameState::GetLocalObserved", 0x303740, kGetLocalObservedPrefix.data(), kGetLocalObservedPrefix.size()},
        .post_command = {"PostCommandToSession", 0x690730, kPostCommandPrefix.data(), kPostCommandPrefix.size()},
        .get_local_player = {
            "CGameState::GetLocalPlayer",
            0x3037c0,
            kGetLocalPlayerPrefix.data(),
            kGetLocalPlayerPrefix.size(),
        },
    },
    .navigation = {
        .windows_fleet_owner_ref_offset = 0x44c,
    },
};

}

const BuildProfile& Stellaris462WindowsProfile() { return kProfile; }
const BuildProfile& ActiveStellarisProfile() { return Stellaris462WindowsProfile(); }

}

#endif
