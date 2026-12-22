// uses-cert: stamp-file GOLD A0D0-0FC4-838C-D1D2
/// @file
/// The command of the role of the BT1058.

#include "bt1058/bt_role_setting.hpp"

#include <array>
#include <utility>

#include "bt1058/bt_settings_constants.hpp"

namespace bt1058 {

namespace {

/// The settings of the role, in the order of RoleCommand.
constexpr auto kRoleSettings = std::to_array<BtSetting>({
    {kKeyModeSetting, kModeSource, BtAtCommand::ModeGet,
     BtAtCommand::ModeSetSource, SettingRestart::ByReboot},
    {kKeyProfileSetting, kAtProfileReadSource, BtAtCommand::ProfileGet,
     BtAtCommand::ProfileSetSource,
     SettingRestart::ByItself},
});

}  // namespace

// uses-cert: stamp GOLD 399D-EEED-9FFC-1C2F
void BtRestartBudget::spend(SettingRestart restart) noexcept
{
    (restart == SettingRestart::ByItself ? self_ : reboot_) =
        RestartUse::Spent;
}

// uses-cert: stamp GOLD 8849-3919-D9DA-135B
RestartUse BtRestartBudget::use(SettingRestart restart) const noexcept
{
    return restart == SettingRestart::ByItself ? self_ : reboot_;
}

// uses-cert: stamp GOLD 5615-0199-1DF6-267A
void BtRoleSetting::plan(const ModuleFirmware& firmware) noexcept
{
    order_ = roleCommands(firmware);
    refused_ = 0;
}

// uses-cert: stamp GOLD 2E30-8318-C584-F5E9
void BtRoleSetting::refuse() noexcept
{
    ++refused_;
}

// uses-cert: stamp GOLD 874B-04A6-9892-F4C6
const BtSetting* BtRoleSetting::current() const noexcept
{
    if (refused_ >= order_.size()) {
        return nullptr;
    }
    const auto index = std::to_underlying(order_[refused_]);
    return &kRoleSettings[static_cast<std::size_t>(index)];
}

}  // namespace bt1058
