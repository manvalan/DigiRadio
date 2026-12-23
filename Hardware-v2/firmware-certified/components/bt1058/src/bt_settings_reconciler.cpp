// uses-cert: stamp-file GOLD 06CD-60A7-67FD-57DE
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

/// Whether the setting is the role held in PROFILE.
// uses-cert: stamp GOLD 1CB8-53B0-EECC-99B6
bool isProfile(const BtSetting& setting) noexcept
{
    return setting.key == kKeyProfileSetting;
}

/// Whether the answer to the query of PROFILE ended without a value.
// uses-cert: stamp GOLD 3C7A-90AA-760F-BBB1
bool lacksProfile(const BtEvent& event, const BtSetting& setting) noexcept
{
    const bool empty = event.kind == BtEventKind::Value &&
                       event.key == setting.key && event.text.empty();
    return isProfile(setting) && (event.kind == BtEventKind::Ok || empty);
}

/// What a value still wrong after the reboot of this power-up means.
// uses-cert: stamp GOLD FC5A-260C-D9FA-529F
ReconcileFailure mismatchFailure(const BtSetting& setting) noexcept
{
    return isProfile(setting) ? ReconcileFailure::RoleUnsupported
                              : ReconcileFailure::NotPersisted;
}

/// Ends the pass with the failure.
// uses-cert: stamp GOLD 3C76-D646-B046-7DDA
void fail(ReconcileAction& action, ReconcileFailure& failure,
          ReconcileFailure reason) noexcept
{
    action = ReconcileAction::Failed;
    failure = reason;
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

// uses-cert: stamp GOLD 265A-08B9-3D58-737F
void BtSettingsReconciler::begin(const ModuleFirmware& firmware) noexcept
{
    role_.plan(firmware);
    const Changes owed = round_.changes;
    round_ = Round{};
    round_.changes = owed;
    action_ = ReconcileAction::Send;
    failure_ = ReconcileFailure::None;
}

// uses-cert: stamp GOLD 52EE-EA6F-E259-255F
void BtSettingsReconciler::markSent() noexcept
{
    if (action_ != ReconcileAction::Send) {
        return;
    }
    // From here an OK answers this line: a query OK never came.
    round_.queryOk = QueryOk::NotDue;
    action_ = ReconcileAction::AwaitReply;
    if (round_.step == Step::Write &&
        isProfile(settingAt(round_.setting, role_))) {
        spent_.profile = ProfileWrite::Spent;
    }
    if (round_.step != Step::Reboot) {
        return;
    }
    spent_.reboot = RestartUse::Spent;
    // The restart applies everything written so far.
    round_.changes = Changes::None;
    action_ = ReconcileAction::AwaitRestart;
}

// uses-cert: stamp GOLD 7969-2270-58AD-5E07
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

// uses-cert: stamp GOLD 96F8-6863-2C81-A522
void BtSettingsReconciler::onTimeout() noexcept
{
    if (round_.step == Step::Query && round_.setting == 0 &&
        action_ == ReconcileAction::AwaitReply && isProfile(*role_.current())) {
        // No value: nothing is written, the other settings still are.
        takeRefusal();
    } else if (isWaiting(action_)) {
        // A set left without answer may have been taken.
        if (round_.step == Step::Write) {
            round_.changes = Changes::Some;
        }
        fail(action_, failure_, ReconcileFailure::NoAnswer);
    }
}

// uses-cert: stamp GOLD 4683-6B3D-C04F-1041
void BtSettingsReconciler::newPowerUp() noexcept
{
    *this = BtSettingsReconciler{};
}

// uses-cert: stamp GOLD 76E0-CE18-64C9-95D1
ReconcileAction BtSettingsReconciler::action() const noexcept
{
    return action_;
}

// uses-cert: stamp GOLD 0C7C-D66A-DA4E-2A74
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

// uses-cert: stamp GOLD FEB8-B801-FF86-9D27
ReconcileFailure BtSettingsReconciler::failure() const noexcept
{
    return failure_;
}

// uses-cert: stamp GOLD 0476-EB96-A0DF-5C79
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
    if (lacksProfile(event, setting)) {
        takeRefusal();
    } else if (event.kind == BtEventKind::Value && event.key == setting.key) {
        round_.queryOk = QueryOk::Due;
        takeValue(setting, event.text);
    }
}

// uses-cert: stamp GOLD 9738-5E69-DBD7-B8B2
void BtSettingsReconciler::takeValue(const BtSetting& setting,
                                     std::string_view value) noexcept
{
    const bool written =
        isProfile(setting) && spent_.profile == ProfileWrite::Spent;
    if (value == setting.expected) {
        advance();
    } else if (spent_.reboot == RestartUse::Spent) {
        fail(action_, failure_, mismatchFailure(setting));
    } else if (!written) {
        round_.step = Step::Write;
        action_ = ReconcileAction::Send;
    } else if (round_.changes == Changes::Some) {
        // The reboot still owed applies the write already made.
        advance();
    } else {
        takeRefusal();
    }
}

// uses-cert: stamp GOLD DF83-8DA9-078E-A369
void BtSettingsReconciler::takeRefusal() noexcept
{
    // Only the role has another command to try.
    if (round_.setting != 0) {
        fail(action_, failure_, ReconcileFailure::Refused);
        return;
    }
    role_.refuse();
    round_.step = Step::Query;
    action_ = ReconcileAction::Send;
    if (role_.current() == nullptr) {
        advance();
    }
}

// uses-cert: stamp GOLD 7AE2-23F7-0DA3-139E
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
        fail(action_, failure_, ReconcileFailure::RoleUnsupported);
    } else {
        action_ = ReconcileAction::Done;
    }
}

}  // namespace bt1058
