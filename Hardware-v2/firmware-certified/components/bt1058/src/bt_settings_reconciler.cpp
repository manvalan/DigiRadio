// uses-cert: stamp-file GOLD 3642-FA0A-DA75-EC75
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

// uses-cert: stamp GOLD 2C55-2328-0E1D-72E0
void BtSettingsReconciler::begin() noexcept
{
    const Changes owed = round_.changes;
    round_ = Round{};
    round_.changes = owed;
    action_ = ReconcileAction::Send;
    failure_ = ReconcileFailure::None;
}

// uses-cert: stamp GOLD 8093-F870-AEA0-17CC
void BtSettingsReconciler::markSent() noexcept
{
    if (action_ != ReconcileAction::Send) {
        return;
    }
    // From here an OK answers this line: a query OK never came.
    round_.queryOk = QueryOk::NotDue;
    if (round_.step == Step::Reboot) {
        budget_ = RebootBudget::Spent;
        round_.changes = Changes::None;
        action_ = ReconcileAction::AwaitRestart;
    } else {
        action_ = ReconcileAction::AwaitReply;
    }
}

// uses-cert: stamp GOLD 4E3A-CC36-E189-20E2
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

// uses-cert: stamp GOLD 0845-AB5B-18D5-DC65
void BtSettingsReconciler::onTimeout() noexcept
{
    if (isWaiting(action_)) {
        fail(ReconcileFailure::NoAnswer);
    }
}

// uses-cert: stamp GOLD 3CA8-74EC-3A82-611A
void BtSettingsReconciler::newPowerUp() noexcept
{
    *this = BtSettingsReconciler{};
}

// uses-cert: stamp GOLD D3AE-EE69-6805-774A
ReconcileAction BtSettingsReconciler::action() const noexcept
{
    return action_;
}

// uses-cert: stamp GOLD B1BF-AA0B-86E5-4C40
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

// uses-cert: stamp GOLD 80DC-B69C-EBED-2A3B
ReconcileFailure BtSettingsReconciler::failure() const noexcept
{
    return failure_;
}

// uses-cert: stamp GOLD 66B6-A0AD-B723-4714
void BtSettingsReconciler::takeReply(const BtEvent& event)
{
    if (round_.step == Step::Query) {
        compare(event);
    } else if (confirms(event, kSettings[round_.setting])) {
        advance();
    }
}

// uses-cert: stamp GOLD 6244-192B-5A3A-4474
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

// uses-cert: stamp GOLD 20F9-893B-5798-68AA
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

// uses-cert: stamp GOLD D38D-FBD1-B03D-77CC
void BtSettingsReconciler::fail(ReconcileFailure reason) noexcept
{
    action_ = ReconcileAction::Failed;
    failure_ = reason;
}

}  // namespace bt1058
