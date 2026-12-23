// uses-cert: stamp-file GOLD 35B8-3297-4A3B-3969
/// @file
/// The firmware of the BT1058, read from its answer to AT+VER.
#pragma once

#include <span>
#include <string>
#include <string_view>
#include <variant>

namespace bt1058 {

/// The versions this firmware knows by name.
enum class KnownFirmware { V2_1_0, V2_1_2 };

/// The command that sets the role "source" on the module.
enum class RoleCommand { ModcfgSource, ProfileSource };

/// A version never seen, or no version at all.
// uses-cert: stamp GOLD 6A5A-5D0F-6171-C7F0
struct UnknownFirmware {
    /// What the module said, at most kBtVersionTextMax bytes; may be empty.
    std::string text;

    /// Same text.
    bool operator==(const UnknownFirmware&) const = default;
};

/// The firmware of the module.
using ModuleFirmware = std::variant<KnownFirmware, UnknownFirmware>;

/// Reads the text after "+VER=", as "FSC-BT1058,V2.1.2,20260923": the
/// second field names the version.
[[nodiscard]] ModuleFirmware parseModuleFirmware(std::string_view version);

/// The role commands to try on this firmware, in order.
[[nodiscard]] std::span<const RoleCommand> roleCommands(
    const ModuleFirmware& firmware) noexcept;

}  // namespace bt1058
