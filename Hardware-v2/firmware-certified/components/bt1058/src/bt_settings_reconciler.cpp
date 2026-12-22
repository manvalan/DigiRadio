// uses-cert: stamp-file GOLD 1CF9-6C85-D96C-031C
/// @file
/// Reconciliation of the settings of the BT1058.

#include "bt1058/bt_settings_reconciler.hpp"

#include <array>
#include <string_view>

#include "bt1058/bt_at_line.hpp"
#include "bt1058/bt_settings_constants.hpp"

namespace bt1058 {

namespace {

/// The settings after the role, in the order they are checked.
constexpr auto kSettings = std::to_array<BtSetting>({
    {kKeyAuxSetting, kAuxI2s, BtAtCommand::AuxGet, BtAtCommand::AuxSetI2s,
     SettingRestart::ByReboot},
    {kKeyI2sSetting, kI2sSlave48k, BtAtCommand::I2sGet,
     BtAtCommand::I2sSetSlave48k, SettingRestart::ByReboot},
});

/// The role and the others.
constexpr std::size_t kSettingCount = 1 + kSettings.size();

/// The setting at the index: the role first. While the index is 0 the role
/// has a command in hand.
// uses-cert: stamp GOLD A57F-146B-1FB6-BC9F
const BtSetting& settingAt(std::size_t index,
                           const BtRoleSetting& role) noexcept
{
    return index == 0 ? *role.current() : kSettings[index - 1];
}

// uses-cert: stamp GOLD A462-7495-CB54-92FA
bool isWaiting(ReconcileAction action) noexcept
{
    return action == ReconcileAction::AwaitReply ||
           action == ReconcileAction::AwaitRestart;
}

/// Whether the line says that the setting has its new value.
// uses-cert: stamp GOLD 52AD-360B-14E5-56BA
bool confirms(const BtEvent& event, const BtSetting& setting) noexcept
{
    if (event.kind == BtEventKind::Ok) {
        return true;
    }
    return event.kind == BtEventKind::Value && event.key == setting.key &&
           event.text == setting.expected;
}

}  // namespace

// uses-cert: stamp GOLD F943-1081-4E17-0B32
void BtSettingsReconciler::begin(const ModuleFirmware& firmware) noexcept
{
    role_.plan(firmware);
    const Changes owed = round_.changes;
    round_ = Round{};
    round_.changes = owed;
    action_ = ReconcileAction::Send;
    failure_ = ReconcileFailure::None;
}

// uses-cert: stamp GOLD DFEF-44C8-519D-CCAB
void BtSettingsReconciler::markSent() noexcept
{
    if (action_ != ReconcileAction::Send) {
        return;
    }
    // From here an OK answers this line: a query OK never came.
    round_.queryOk = QueryOk::NotDue;
    action_ = ReconcileAction::AwaitReply;
    if (round_.step == Step::Reboot) {
        budget_.spend(SettingRestart::ByReboot);
    } else if (round_.step == Step::Write &&
               settingAt(round_.setting, role_).restart ==
                   SettingRestart::ByItself) {
        budget_.spend(SettingRestart::ByItself);
    } else {
        return;
    }
    // The restart applies everything written so far.
    round_.changes = Changes::None;
    action_ = ReconcileAction::AwaitRestart;
}

// uses-cert: stamp GOLD 7154-F533-AFCD-443D
void BtSettingsReconciler::onEvent(const BtEvent& event)
{
    if (event.kind == BtEventKind::Ok && round_.queryOk == QueryOk::Due) {
        round_.queryOk = QueryOk::NotDue;
    } else if (event.kind == BtEventKind::Error && isWaiting(action_)) {
        takeRefusal();
    } else if (action_ == ReconcileAction::AwaitReply) {
        takeReply(event);
    }
}

// uses-cert: stamp GOLD 9061-7D3E-B4B0-BA1E
void BtSettingsReconciler::onTimeout() noexcept
{
    if (isWaiting(action_)) {
        // A set left without answer may have been taken.
        if (round_.step == Step::Write) {
            round_.changes = Changes::Some;
        }
        fail(ReconcileFailure::NoAnswer);
    }
}

// uses-cert: stamp GOLD BBC2-B980-B316-BA5E
void BtSettingsReconciler::newPowerUp() noexcept
{
    *this = BtSettingsReconciler{};
}

// uses-cert: stamp GOLD 8CE1-4596-EF46-A0B7
ReconcileAction BtSettingsReconciler::action() const noexcept
{
    return action_;
}

// uses-cert: stamp GOLD C1B7-A7ED-AF69-8C00
std::string_view BtSettingsReconciler::lineToSend() const noexcept
{
    if (action_ != ReconcileAction::Send) {
        return {};
    }
    if (round_.step == Step::Reboot) {
        return atLine(BtAtCommand::Reboot);
    }
    const BtSetting& setting = settingAt(round_.setting, role_);
    return atLine(round_.step == Step::Query ? setting.get : setting.set);
}

// uses-cert: stamp GOLD 8838-2622-24F0-073B
ReconcileFailure BtSettingsReconciler::failure() const noexcept
{
    return failure_;
}

// uses-cert: stamp GOLD 4F6C-DB0B-46E6-31D4
void BtSettingsReconciler::takeReply(const BtEvent& event)
{
    const BtSetting& setting = settingAt(round_.setting, role_);
    if (round_.step != Step::Query) {
        if (confirms(event, setting)) {
            round_.changes = Changes::Some;
            advance();
        }
        return;
    }
    if (event.kind != BtEventKind::Value || event.key != setting.key) {
        return;
    }
    round_.queryOk = QueryOk::Due;
    if (event.text == setting.expected) {
        advance();
    } else if (budget_.use(setting.restart) == RestartUse::Spent) {
        fail(ReconcileFailure::NotPersisted);
    } else {
        round_.step = Step::Write;
        action_ = ReconcileAction::Send;
    }
}

// uses-cert: stamp GOLD E81E-DDC2-C543-DDEB
void BtSettingsReconciler::takeRefusal() noexcept
{
    // Only the role has another command to try.
    if (round_.setting != 0) {
        fail(ReconcileFailure::Refused);
        return;
    }
    role_.refuse();
    round_.step = Step::Query;
    action_ = ReconcileAction::Send;
    if (role_.current() == nullptr) {
        advance();
    }
}

// uses-cert: stamp GOLD 54B1-0CE7-2157-B541
void BtSettingsReconciler::advance() noexcept
{
    ++round_.setting;
    round_.step = Step::Query;
    action_ = ReconcileAction::Send;
    if (round_.setting < kSettingCount) {
        return;
    }
    if (round_.changes == Changes::Some) {
        round_.step = Step::Reboot;
    } else if (role_.current() == nullptr) {
        fail(ReconcileFailure::RoleUnsupported);
    } else {
        action_ = ReconcileAction::Done;
    }
}

// uses-cert: stamp GOLD 41DC-383A-A6BC-2D1B
void BtSettingsReconciler::fail(ReconcileFailure reason) noexcept
{
    action_ = ReconcileAction::Failed;
    failure_ = reason;
}

}  // namespace bt1058
