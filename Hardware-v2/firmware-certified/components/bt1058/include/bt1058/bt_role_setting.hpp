// uses-cert: stamp-file GOLD 47FE-5A19-E92E-63B2
/// @file
/// The settings of the BT1058 and the choice of the command of its role.
#pragma once

#include <cstddef>
#include <span>
#include <string_view>

#include "bt1058/bt_at_line.hpp"
#include "bt1058/bt_module_firmware.hpp"
#include "bt1058/bt_version_constants.hpp"

namespace bt1058 {

/// One setting: how to ask it, what it must be and how to write it.
// uses-cert: stamp GOLD 6B61-DA0E-B470-A4EF
struct BtSetting {
    /// Key of its value line.
    std::string_view key;
    /// What it must be.
    std::string_view expected;
    /// The query.
    BtAtCommand get;
    /// The set, with the expected value.
    BtAtCommand set;
};

/// Whether this power-up already had its restart.
enum class RestartUse { Available, Spent };

/// The role commands of the firmware, tried one after the other while the
/// module refuses them.
// uses-cert: stamp GOLD 055C-C33C-8FFB-E7EA
class BtRoleSetting {
public:
    /// Takes the commands of the firmware and starts from the first.
    void plan(const ModuleFirmware& firmware) noexcept;

    /// The module refused the command in hand: takes the next one.
    void refuse() noexcept;

    /// The setting of the command in hand; nullptr when all were refused.
    [[nodiscard]] const BtSetting* current() const noexcept;

private:
    std::span<const RoleCommand> order_ = kBtRolesUnknown;
    std::size_t refused_ = 0;
};

}  // namespace bt1058
