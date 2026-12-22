// uses-cert: stamp-file GOLD 00F8-5681-DEB9-0FD7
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
    {kKeyAuxSetting, kAuxI2s, BtAtCommand::AuxGet, BtAtCommand::AuxSetI2s},
    {kKeyI2sSetting, kI2sSlave48k, BtAtCommand::I2sGet,
     BtAtCommand::I2sSetSlave48k},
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

// uses-cert: stamp GOLD D802-CE68-F941-2D47
void BtSettingsReconciler::begin(const ModuleFirmware& firmware) noexcept
{
    role_.plan(firmware);
    const Changes owed = round_.changes;
    round_ = Round{};
    round_.changes = owed;
    action_ = ReconcileAction::Send;
    failure_ = ReconcileFailure::None;
}

// uses-cert: stamp GOLD 941F-A819-6AD2-193D
void BtSettingsReconciler::markSent() noexcept
{
    if (action_ != ReconcileAction::Send) {
        return;
    }
    // From here an OK answers this line: a query OK never came.
    round_.queryOk = QueryOk::NotDue;
    action_ = ReconcileAction::AwaitReply;
    if (round_.step != Step::Reboot) {
        return;
    }
    reboot_ = RestartUse::Spent;
    // The restart applies everything written so far.
    round_.changes = Changes::None;
    action_ = ReconcileAction::AwaitRestart;
}

// uses-cert: stamp GOLD F65D-123F-D09B-0339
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

// uses-cert: stamp GOLD E3BB-FC25-1FA6-2A6E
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

// uses-cert: stamp GOLD B426-78C6-EFAC-2742
void BtSettingsReconciler::newPowerUp() noexcept
{
    *this = BtSettingsReconciler{};
}

// uses-cert: stamp GOLD 4C35-0DD7-B1BC-A8AF
ReconcileAction BtSettingsReconciler::action() const noexcept
{
    return action_;
}

// uses-cert: stamp GOLD 3240-9322-1D7E-006F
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

// uses-cert: stamp GOLD 517B-2E0C-1AF9-CF67
ReconcileFailure BtSettingsReconciler::failure() const noexcept
{
    return failure_;
}

// uses-cert: stamp GOLD CA1A-F4BF-675F-871E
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
    } else if (reboot_ == RestartUse::Spent) {
        fail(ReconcileFailure::NotPersisted);
    } else {
        round_.step = Step::Write;
        action_ = ReconcileAction::Send;
    }
}

// uses-cert: stamp GOLD 0D1C-03A1-E382-5D7A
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

// uses-cert: stamp GOLD AE78-D373-3CE1-F39F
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

// uses-cert: stamp GOLD FFF2-F825-218B-BBFB
void BtSettingsReconciler::fail(ReconcileFailure reason) noexcept
{
    action_ = ReconcileAction::Failed;
    failure_ = reason;
}

}  // namespace bt1058
