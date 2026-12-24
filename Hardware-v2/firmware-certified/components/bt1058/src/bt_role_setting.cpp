// uses-cert: stamp-file GOLD 8B12-7CAB-D2CD-C1F7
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
     BtAtCommand::ModeSetSource},
    {kKeyProfileSetting, kAtProfileReadSource, BtAtCommand::ProfileGet,
     BtAtCommand::ProfileSetSource},
});

}  // namespace

// uses-cert: stamp GOLD C1D0-735B-B686-11A1
void BtRoleSetting::plan(const ModuleFirmware& firmware) noexcept
{
    order_ = roleCommands(firmware);
    refused_ = 0;
}

// uses-cert: stamp GOLD 8CF2-3BEE-9789-ED61
void BtRoleSetting::refuse() noexcept
{
    ++refused_;
}

// uses-cert: stamp GOLD 5EF5-3219-E7AB-5450
const BtSetting* BtRoleSetting::current() const noexcept
{
    if (refused_ >= order_.size()) {
        return nullptr;
    }
    const auto index = std::to_underlying(order_[refused_]);
    return &kRoleSettings[static_cast<std::size_t>(index)];
}

}  // namespace bt1058
