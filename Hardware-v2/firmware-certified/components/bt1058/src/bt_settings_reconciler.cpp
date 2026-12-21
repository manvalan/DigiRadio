// uses-cert: stamp-file GOLD D7AF-1471-5112-D974
/// @file
/// Reconciliation of the settings of the BT1058.

#include "bt1058/bt_settings_reconciler.hpp"

#include <array>
#include <string_view>

#include "bt1058/bt_at_line.hpp"
#include "bt1058/bt_settings_constants.hpp"

namespace bt1058 {

namespace {

/// One setting: how to ask it, what it must be and how to write it.
// uses-cert: stamp GOLD 9355-ECF1-C55E-268A
struct Setting {
    std::string_view key;
    std::string_view expected;
    BtAtCommand get;
    BtAtCommand set;
};

/// The settings, in the order they are checked.
constexpr auto kSettings = std::to_array<Setting>({
    {kKeyModeSetting, kModeSource, BtAtCommand::ModeGet,
     BtAtCommand::ModeSetSource},
    {kKeyAuxSetting, kAuxI2s, BtAtCommand::AuxGet, BtAtCommand::AuxSetI2s},
    {kKeyI2sSetting, kI2sSlave48k, BtAtCommand::I2sGet,
     BtAtCommand::I2sSetSlave48k},
});

// uses-cert: stamp GOLD A462-7495-CB54-92FA
bool isWaiting(ReconcileAction action) noexcept
{
    return action == ReconcileAction::AwaitReply ||
           action == ReconcileAction::AwaitRestart;
}

/// Whether the line says that the setting has its new value.
// uses-cert: stamp GOLD 5F52-D1DD-F1EA-B62A
bool confirms(const BtEvent& event, const Setting& setting) noexcept
{
    if (event.kind == BtEventKind::Ok) {
        return true;
    }
    return event.kind == BtEventKind::Value && event.key == setting.key &&
           event.text == setting.expected;
}

}  // namespace

// uses-cert: stamp GOLD 6761-D8B1-A0DB-D20F
void BtSettingsReconciler::begin() noexcept
{
    const Changes owed = round_.changes;
    round_ = Round{};
    round_.changes = owed;
    action_ = ReconcileAction::Send;
    failure_ = ReconcileFailure::None;
}

// uses-cert: stamp GOLD 5268-2306-28E8-CDC0
void BtSettingsReconciler::markSent() noexcept
{
    if (action_ != ReconcileAction::Send) {
        return;
    }
    if (round_.step == Step::Reboot) {
        budget_ = RebootBudget::Spent;
        round_.changes = Changes::None;
        action_ = ReconcileAction::AwaitRestart;
    } else {
        action_ = ReconcileAction::AwaitReply;
    }
}

// uses-cert: stamp GOLD 54E3-9DEE-0791-C061
void BtSettingsReconciler::onEvent(const BtEvent& event)
{
    if (event.kind == BtEventKind::Ok && round_.queryOk == QueryOk::Due) {
        round_.queryOk = QueryOk::NotDue;
    } else if (event.kind == BtEventKind::Error && isWaiting(action_)) {
        fail(ReconcileFailure::Refused);
    } else if (action_ == ReconcileAction::AwaitReply) {
        takeReply(event);
    }
}

// uses-cert: stamp GOLD D1D0-6B6B-4DBE-8284
void BtSettingsReconciler::onTimeout() noexcept
{
    if (isWaiting(action_)) {
        fail(ReconcileFailure::NoAnswer);
    }
}

// uses-cert: stamp GOLD D178-062B-B8C8-85ED
void BtSettingsReconciler::newPowerUp() noexcept
{
    *this = BtSettingsReconciler{};
}

// uses-cert: stamp GOLD 53A8-A339-2AB5-F0EB
ReconcileAction BtSettingsReconciler::action() const noexcept
{
    return action_;
}

// uses-cert: stamp GOLD 49A2-1F84-BD7F-4ADF
std::string_view BtSettingsReconciler::lineToSend() const noexcept
{
    if (action_ != ReconcileAction::Send) {
        return {};
    }
    if (round_.step == Step::Reboot) {
        return atLine(BtAtCommand::Reboot);
    }
    const Setting& setting = kSettings[round_.setting];
    return atLine(round_.step == Step::Query ? setting.get : setting.set);
}

// uses-cert: stamp GOLD 9E7B-B3DE-EEFC-C1E0
ReconcileFailure BtSettingsReconciler::failure() const noexcept
{
    return failure_;
}

// uses-cert: stamp GOLD E7DB-F43E-08B8-98CF
void BtSettingsReconciler::takeReply(const BtEvent& event)
{
    if (round_.step == Step::Query) {
        compare(event);
    } else if (confirms(event, kSettings[round_.setting])) {
        advance();
    }
}

// uses-cert: stamp GOLD B044-0DE7-2FFB-3E95
void BtSettingsReconciler::compare(const BtEvent& event)
{
    const Setting& setting = kSettings[round_.setting];
    if (event.kind != BtEventKind::Value || event.key != setting.key) {
        return;
    }
    round_.queryOk = QueryOk::Due;
    if (event.text == setting.expected) {
        advance();
    } else if (budget_ == RebootBudget::Spent) {
        fail(ReconcileFailure::NotPersisted);
    } else {
        round_.step = Step::Write;
        round_.changes = Changes::Some;
        action_ = ReconcileAction::Send;
    }
}

// uses-cert: stamp GOLD 15CB-EE04-9B75-49AD
void BtSettingsReconciler::advance() noexcept
{
    ++round_.setting;
    round_.step = Step::Query;
    action_ = ReconcileAction::Send;
    if (round_.setting < kSettings.size()) {
        return;
    }
    if (round_.changes == Changes::Some) {
        round_.step = Step::Reboot;
    } else {
        action_ = ReconcileAction::Done;
    }
}

// uses-cert: stamp GOLD F7F2-D8BF-6859-D6A2
void BtSettingsReconciler::fail(ReconcileFailure reason) noexcept
{
    action_ = ReconcileAction::Failed;
    failure_ = reason;
}

}  // namespace bt1058
