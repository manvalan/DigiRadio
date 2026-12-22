// uses-cert: stamp-file GOLD 4923-DCF5-E0DE-A1C8
/// @file
/// Waits around the reconciliation of the settings of the BT1058.

#include "bt1058/bt_settings_supervisor.hpp"

#include <cstdint>
#include <string_view>

#include "bt1058/bt_constants.hpp"

namespace bt1058 {

// uses-cert: stamp GOLD 674E-8588-5988-354E
void BtSettingsSupervisor::begin() noexcept { identity_.ask(); }

// uses-cert: stamp GOLD F64B-F718-368D-0587
void BtSettingsSupervisor::newPowerUp() noexcept
{
    identity_.conclude();
    reconciler_.newPowerUp();
    backoff_.reset();
}

// uses-cert: stamp GOLD C083-D153-7765-4E40
void BtSettingsSupervisor::onLine(const BtEvent& event)
{
    if (isAsking()) {
        identity_.onLine(event);
    } else if (action() == ReconcileAction::AwaitReply) {
        reconciler_.onEvent(event);
    }
}

// uses-cert: stamp GOLD E009-3F22-270E-F8CD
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

// uses-cert: stamp GOLD 3CBB-F646-4222-A480
void BtSettingsSupervisor::markSent(core::Instant<core::ms> now) noexcept
{
    if (isAsking()) {
        identity_.markSent();
    } else {
        reconciler_.markSent();
    }
    since_ = now;
}

// uses-cert: stamp GOLD BBE6-29EE-99D2-047A
void BtSettingsSupervisor::tick(core::Instant<core::ms> now) noexcept
{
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

// uses-cert: stamp GOLD AC74-FF68-8918-EC59
ReconcileAction BtSettingsSupervisor::action() const noexcept
{
    return isAsking() ? identity_.action() : reconciler_.action();
}

// uses-cert: stamp GOLD 2D10-85F5-19A5-F290
ReconcileFailure BtSettingsSupervisor::failure() const noexcept
{
    return isAsking() ? ReconcileFailure::None : reconciler_.failure();
}

// uses-cert: stamp GOLD 8880-CE7A-B0E1-20E1
std::string_view BtSettingsSupervisor::lineToSend() const noexcept
{
    return isAsking() ? identity_.lineToSend() : reconciler_.lineToSend();
}

// uses-cert: stamp GOLD B00C-1426-19C5-296B
void BtSettingsSupervisor::giveUp(core::Instant<core::ms> now) noexcept
{
    reconciler_.onTimeout();
    backoff_.grow();
    since_ = now;
}

// uses-cert: stamp GOLD B655-2A99-F2D7-940A
bool BtSettingsSupervisor::isAsking() const noexcept
{
    return identity_.action() != ReconcileAction::Done;
}

}  // namespace bt1058
