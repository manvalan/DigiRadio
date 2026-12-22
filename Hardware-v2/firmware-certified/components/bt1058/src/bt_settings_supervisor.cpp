// uses-cert: stamp-file GOLD 1759-6E67-C80B-46D2
/// @file
/// Waits around the reconciliation of the settings of the BT1058.

#include "bt1058/bt_settings_supervisor.hpp"

#include <cstdint>
#include <string_view>

#include "bt1058/bt_constants.hpp"

namespace bt1058 {

// uses-cert: stamp GOLD E869-619B-A220-B6EB
void BtSettingsSupervisor::begin() noexcept { reconciler_.begin(); }

// uses-cert: stamp GOLD 047C-D2A1-170D-AECC
void BtSettingsSupervisor::newPowerUp() noexcept { reconciler_.newPowerUp(); }

// uses-cert: stamp GOLD 3D94-71FE-458D-E0E0
void BtSettingsSupervisor::onLine(const BtEvent& event)
{
    if (action() == ReconcileAction::AwaitReply) {
        reconciler_.onEvent(event);
    }
}

// uses-cert: stamp GOLD F0B4-E279-DE8A-42E3
void BtSettingsSupervisor::onAnswer(BtAnswerOutcome outcome,
                                    std::uint32_t nowMs)
{
    if (outcome == BtAnswerOutcome::TimedOut) {
        // A restart has its own, longer time.
        if (action() != ReconcileAction::AwaitRestart) {
            giveUp(nowMs);
        }
        return;
    }
    const bool accepted = outcome == BtAnswerOutcome::Ok;
    reconciler_.onEvent(BtEvent{
        accepted ? BtEventKind::Ok : BtEventKind::Error, {}, {}, 0});
    // A query closed by OK without its value will never get it.
    if (accepted && action() == ReconcileAction::AwaitReply) {
        giveUp(nowMs);
    }
}

// uses-cert: stamp GOLD D2D7-6800-D34A-6897
void BtSettingsSupervisor::markSent(std::uint32_t nowMs) noexcept
{
    reconciler_.markSent();
    sinceMs_ = nowMs;
}

// uses-cert: stamp GOLD 2035-9509-AC8D-BBEE
void BtSettingsSupervisor::tick(std::uint32_t nowMs) noexcept
{
    const std::uint32_t waitedMs = nowMs - sinceMs_;
    if (action() == ReconcileAction::AwaitRestart &&
        waitedMs >= kBtBannerTimeoutMs) {
        giveUp(nowMs);
    } else if (failure() == ReconcileFailure::NoAnswer &&
               waitedMs >= kBtRetryPauseMs) {
        begin();
    }
}

// uses-cert: stamp GOLD 9FD3-B226-7E9F-04A0
ReconcileAction BtSettingsSupervisor::action() const noexcept
{
    return reconciler_.action();
}

// uses-cert: stamp GOLD 951E-8DF2-7E06-8E2B
ReconcileFailure BtSettingsSupervisor::failure() const noexcept
{
    return reconciler_.failure();
}

// uses-cert: stamp GOLD C45E-6F84-9F00-26AF
std::string_view BtSettingsSupervisor::lineToSend() const noexcept
{
    return reconciler_.lineToSend();
}

// uses-cert: stamp GOLD B9F1-C3A7-DBC3-8330
void BtSettingsSupervisor::giveUp(std::uint32_t nowMs) noexcept
{
    reconciler_.onTimeout();
    sinceMs_ = nowMs;
}

}  // namespace bt1058
