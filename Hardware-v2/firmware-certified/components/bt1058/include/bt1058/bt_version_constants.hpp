// uses-cert: stamp-file GOLD 2F46-DEF5-EEDB-DD14
/// @file
/// Firmware versions of the FSC-BT1058 this firmware knows by name.
#pragma once

#include <array>
#include <cstddef>
#include <span>

#include "bt1058/bt_module_firmware.hpp"

namespace bt1058 {

/// Version text of the firmware the board was brought up with.
constexpr char kBtVersionV210[] = "V2.1.0";

/// Version text of the firmware that answers ERROR to AT+MODCFG.
constexpr char kBtVersionV212[] = "V2.1.2";

/// What separates the fields of the +VER line: model, version, date.
constexpr char kBtVersionSeparator = ',';

/// Most bytes kept of the text of an unknown version.
constexpr std::size_t kBtVersionTextMax = 48;

/// Capabilities: the role commands of each firmware, tried in this order.
inline constexpr auto kBtRolesV210 =
    std::to_array<RoleCommand>({RoleCommand::ModcfgSource});
inline constexpr auto kBtRolesV212 =
    std::to_array<RoleCommand>({RoleCommand::ProfileSource});

/// On an unknown firmware both are tried, MODCFG first.
inline constexpr auto kBtRolesUnknown = std::to_array<RoleCommand>(
    {RoleCommand::ModcfgSource, RoleCommand::ProfileSource});

/// The role commands of the known versions, in the order of KnownFirmware.
inline constexpr auto kBtRolesByVersion =
    std::to_array<std::span<const RoleCommand>>({kBtRolesV210, kBtRolesV212});

}  // namespace bt1058
