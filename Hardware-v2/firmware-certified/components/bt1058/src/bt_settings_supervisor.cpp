// uses-cert: stamp-file GOLD E6A5-7DEC-AE5C-F4A1
/// @file
/// Waits around the reconciliation of the settings of the BT1058.

#include "bt1058/bt_settings_supervisor.hpp"

#include <cstdint>
#include <string_view>

#include "bt1058/bt_constants.hpp"

namespace bt1058 {

// uses-cert: stamp GOLD 5B4A-F9D0-F1EF-5D7F
void BtSettingsSupervisor::begin() noexcept { reconciler_.begin(); }

// uses-cert: stamp GOLD 578F-7B26-6D7F-4BAC
void BtSettingsSupervisor::newPowerUp() noexcept { reconciler_.newPowerUp(); }

// uses-cert: stamp GOLD 5355-4562-7DF6-2D94
void BtSettingsSupervisor::onLine(const BtEvent& event)
{
    if (action() == ReconcileAction::AwaitReply) {
        reconciler_.onEvent(event);
    }
}

// uses-cert: stamp GOLD B79E-75FA-45E9-88D6
void BtSettingsSupervisor::onAnswer(BtAnswerOutcome outcome,
                                    core::Instant<core::ms> now)
{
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

// uses-cert: stamp GOLD 5678-7B97-C3E7-7206
void BtSettingsSupervisor::markSent(core::Instant<core::ms> now) noexcept
{
    reconciler_.markSent();
    since_ = now;
}

// uses-cert: stamp GOLD 76FC-F15A-AFA3-0CB2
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

// uses-cert: stamp GOLD EFC2-DD43-E25E-DB20
ReconcileAction BtSettingsSupervisor::action() const noexcept
{
    return reconciler_.action();
}

// uses-cert: stamp GOLD 9279-D773-AAA3-2125
ReconcileFailure BtSettingsSupervisor::failure() const noexcept
{
    return reconciler_.failure();
}

// uses-cert: stamp GOLD A750-76D8-D5C8-69E6
std::string_view BtSettingsSupervisor::lineToSend() const noexcept
{
    return reconciler_.lineToSend();
}

// uses-cert: stamp GOLD 438D-CC52-515E-5B07
void BtSettingsSupervisor::giveUp(core::Instant<core::ms> now) noexcept
{
    reconciler_.onTimeout();
    since_ = now;
}

}  // namespace bt1058
