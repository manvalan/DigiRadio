// uses-cert: stamp-file GOLD 37A3-6869-E83F-EA3E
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

/// How a written setting takes effect.
enum class SettingRestart {
    /// With the AT+REBOOT that closes the round.
    ByReboot,
    /// The module restarts by itself after the set.
    ByItself,
};

/// One setting: how to ask it, what it must be and how to write it.
// uses-cert: stamp GOLD 45AC-22C5-56F3-9237
struct BtSetting {
    /// Key of its value line.
    std::string_view key;
    /// What it must be.
    std::string_view expected;
    /// The query.
    BtAtCommand get;
    /// The set, with the expected value.
    BtAtCommand set;
    /// How the set takes effect.
    SettingRestart restart;
};

/// Whether this power-up already had a restart of that kind.
enum class RestartUse { Available, Spent };

/// The restarts of one power-up: one of each kind, so that a value that
/// does not persist is never written in a loop.
// uses-cert: stamp GOLD CE6F-5DC6-7B72-DFC2
class BtRestartBudget {
public:
    /// The restart of that kind was asked.
    void spend(SettingRestart restart) noexcept;

    /// Whether the restart of that kind may still be asked.
    [[nodiscard]] RestartUse use(SettingRestart restart) const noexcept;

private:
    RestartUse reboot_ = RestartUse::Available;
    RestartUse self_ = RestartUse::Available;
};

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
