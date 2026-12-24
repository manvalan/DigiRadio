// uses-cert: stamp-file GOLD 0081-63BF-E1E9-DCDD
/// @file
/// Waits around the reconciliation of the settings of the BT1058.

#include "bt1058/bt_settings_supervisor.hpp"

#include <cstdint>
#include <string_view>

#include "bt1058/bt_constants.hpp"

namespace bt1058 {

// uses-cert: stamp GOLD 49D2-672E-1604-0B75
void BtSettingsSupervisor::begin() noexcept { identity_.ask(); }

// uses-cert: stamp GOLD EED6-E0AC-066F-460A
void BtSettingsSupervisor::newPowerUp() noexcept
{
    identity_.conclude();
    reconciler_.newPowerUp();
    backoff_.reset();
}

// uses-cert: stamp GOLD 8699-2935-97F3-1391
void BtSettingsSupervisor::onLine(const BtEvent& event)
{
    if (isAsking()) {
        identity_.onLine(event);
    } else if (action() == ReconcileAction::AwaitReply) {
        reconciler_.onEvent(event);
    }
}

// uses-cert: stamp GOLD 92A7-4621-63B9-7D17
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

// uses-cert: stamp GOLD 65F6-421B-014E-5796
void BtSettingsSupervisor::markSent(core::Instant<core::ms> now) noexcept
{
    if (isAsking()) {
        identity_.markSent();
    } else {
        reconciler_.markSent();
    }
    since_ = now;
}

// uses-cert: stamp GOLD DA1C-3B63-B803-3DAD
void BtSettingsSupervisor::tick(core::Instant<core::ms> now,
                                DspClock clock) noexcept
{
    clock_ = clock;
    const core::Delay<core::ms> waited = now - since_;
    if (action() == ReconcileAction::Done) {
        backoff_.reset();
    }
    if (action() == ReconcileAction::AwaitRestart &&
        waited >= core::Delay<core::ms>{kBtBannerTimeoutMs}) {
        giveUp(now);
    } else if (failure() == ReconcileFailure::NoAnswer &&
               waited >= backoff_.pause()) {
        begin();
    }
}

// uses-cert: stamp GOLD A09B-DD2E-8FED-05E7
ReconcileAction BtSettingsSupervisor::action() const noexcept
{
    return isAsking() ? identity_.action() : reconciler_.action();
}

// uses-cert: stamp GOLD A7DC-AF1B-6421-04B4
ReconcileFailure BtSettingsSupervisor::failure() const noexcept
{
    return isAsking() ? ReconcileFailure::None : reconciler_.failure();
}

// uses-cert: stamp GOLD 5E61-9F2B-C89E-6122
std::string_view BtSettingsSupervisor::lineToSend() const noexcept
{
    return isAsking() ? identity_.lineToSend() : reconciler_.lineToSend();
}

// uses-cert: stamp GOLD 014A-7FB1-5518-3A6B
bool BtSettingsSupervisor::isHeld() const noexcept
{
    return clock_ == DspClock::Absent && action() == ReconcileAction::Send;
}

// uses-cert: stamp GOLD A339-86D6-959F-F668
void BtSettingsSupervisor::giveUp(core::Instant<core::ms> now) noexcept
{
    reconciler_.onTimeout();
    backoff_.grow();
    since_ = now;
}

// uses-cert: stamp GOLD AEF8-C5FB-B8B2-B90E
bool BtSettingsSupervisor::isAsking() const noexcept
{
    return identity_.action() != ReconcileAction::Done;
}

}  // namespace bt1058
