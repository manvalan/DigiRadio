// uses-cert: stamp-file GOLD 335D-604F-3579-2986
/// @file
/// Reading of the firmware version of the BT1058.

#include "bt1058/bt_module_firmware.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <utility>

#include "bt1058/bt_version_constants.hpp"

namespace bt1058 {

namespace {

/// The text of a known version and its name.
// uses-cert: stamp GOLD 2598-5A61-0B2C-4FE5
struct NamedVersion {
    std::string_view text;
    KnownFirmware firmware;
};

constexpr auto kKnown = std::to_array<NamedVersion>({
    {kBtVersionV210, KnownFirmware::V2_1_0},
    {kBtVersionV212, KnownFirmware::V2_1_2},
});

/// The second field of the +VER text; empty when there is none.
// uses-cert: stamp GOLD 576C-DD1E-7AF3-6DFF
std::string_view versionField(std::string_view text) noexcept
{
    const std::size_t first = text.find(kBtVersionSeparator);
    if (first == std::string_view::npos) {
        return {};
    }
    const std::string_view rest = text.substr(first + 1);
    return rest.substr(0, rest.find(kBtVersionSeparator));
}

}  // namespace

// uses-cert: stamp GOLD 80A2-3734-EBC7-6F40
ModuleFirmware parseModuleFirmware(std::string_view version)
{
    const auto known =
        std::ranges::find(kKnown, versionField(version), &NamedVersion::text);
    if (known != kKnown.end()) {
        return known->firmware;
    }
    return UnknownFirmware{
        std::string(version.substr(0, kBtVersionTextMax))};
}

// uses-cert: stamp GOLD AAD8-37D8-7E9F-300E
std::span<const RoleCommand> roleCommands(
    const ModuleFirmware& firmware) noexcept
{
    const auto* known = std::get_if<KnownFirmware>(&firmware);
    if (known == nullptr) {
        return kBtRolesUnknown;
    }
    return kBtRolesByVersion[static_cast<std::size_t>(
        std::to_underlying(*known))];
}

}  // namespace bt1058
