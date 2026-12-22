// uses-cert: stamp-file GOLD 8428-E526-16B8-495C
/// @file
/// Waits around the reconciliation of the settings of the BT1058.

#include "bt1058/bt_settings_supervisor.hpp"

#include <cstdint>
#include <string_view>

#include "bt1058/bt_constants.hpp"

namespace bt1058 {

// uses-cert: stamp GOLD 2D6F-1B41-2BF6-85F6
void BtSettingsSupervisor::begin() noexcept { identity_.ask(); }

// uses-cert: stamp GOLD E889-A1DA-DAE4-D2B3
void BtSettingsSupervisor::newPowerUp() noexcept
{
    identity_.conclude();
    reconciler_.newPowerUp();
}

// uses-cert: stamp GOLD 5FA0-7EBF-EAF7-7222
void BtSettingsSupervisor::onLine(const BtEvent& event)
{
    if (isAsking()) {
        identity_.onLine(event);
    } else if (action() == ReconcileAction::AwaitReply) {
        reconciler_.onEvent(event);
    }
}

// uses-cert: stamp GOLD 7DFB-39FD-31D6-56B1
void BtSettingsSupervisor::onAnswer(BtAnswerOutcome outcome,
                                    core::Instant<core::ms> now)
{
    // Any end of AT+VER goes on: a firmware that does not say is unknown.
    if (identity_.action() == ReconcileAction::AwaitReply) {
        identity_.conclude();
        reconciler_.begin(identity_.firmware());
        return;
    }
    if (outcome == BtAnswerOutcome::TimedOut) {
        // A restart has its own, longer time.
        if (action() != ReconcileAction::AwaitRestart) {
            giveUp(now);
        }
        return;
    }
    const bool accepted = outcome == BtAnswerOutcome::Ok;
    reconciler_.onEvent(BtEvent{
        accepted ? BtEventKind::Ok : BtEventKind::Error, {}, {}, 0});
    // A query closed by OK without its value will never get it.
    if (accepted && action() == ReconcileAction::AwaitReply) {
        giveUp(now);
    }
}

// uses-cert: stamp GOLD C194-EFA1-A770-5702
void BtSettingsSupervisor::markSent(core::Instant<core::ms> now) noexcept
{
    if (isAsking()) {
        identity_.markSent();
    } else {
        reconciler_.markSent();
    }
    since_ = now;
}

// uses-cert: stamp GOLD 11DD-9EEC-7320-EEBC
void BtSettingsSupervisor::tick(core::Instant<core::ms> now) noexcept
{
    const core::Delay<core::ms> waited = now - since_;
    if (action() == ReconcileAction::AwaitRestart &&
        waited >= core::Delay<core::ms>{kBtBannerTimeoutMs}) {
        giveUp(now);
    } else if (failure() == ReconcileFailure::NoAnswer &&
               waited >= core::Delay<core::ms>{kBtRetryPauseMs}) {
        begin();
    }
}

// uses-cert: stamp GOLD 7324-8017-F328-C79A
ReconcileAction BtSettingsSupervisor::action() const noexcept
{
    return isAsking() ? identity_.action() : reconciler_.action();
}

// uses-cert: stamp GOLD 32FD-CAA8-FF0E-91CD
ReconcileFailure BtSettingsSupervisor::failure() const noexcept
{
    return isAsking() ? ReconcileFailure::None : reconciler_.failure();
}

// uses-cert: stamp GOLD BDBF-5BA8-5364-596E
std::string_view BtSettingsSupervisor::lineToSend() const noexcept
{
    return isAsking() ? identity_.lineToSend() : reconciler_.lineToSend();
}

// uses-cert: stamp GOLD 4D5F-F721-5A78-9C0E
void BtSettingsSupervisor::giveUp(core::Instant<core::ms> now) noexcept
{
    reconciler_.onTimeout();
    since_ = now;
}

// uses-cert: stamp GOLD F350-C180-219E-E0AA
bool BtSettingsSupervisor::isAsking() const noexcept
{
    return identity_.action() != ReconcileAction::Done;
}

}  // namespace bt1058
