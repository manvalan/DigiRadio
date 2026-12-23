// uses-cert: stamp-file GOLD 11AE-491E-4738-971A
/// @file
/// Waits around the reconciliation of the settings of the BT1058.

#include "bt1058/bt_settings_supervisor.hpp"

#include <cstdint>
#include <string_view>

#include "bt1058/bt_constants.hpp"

namespace bt1058 {

// uses-cert: stamp GOLD 6EA1-D928-D378-7B50
void BtSettingsSupervisor::begin() noexcept { identity_.ask(); }

// uses-cert: stamp GOLD B045-EB55-CCDF-AD86
void BtSettingsSupervisor::newPowerUp() noexcept
{
    identity_.conclude();
    reconciler_.newPowerUp();
    backoff_.reset();
}

// uses-cert: stamp GOLD 4A43-4D70-325F-62BF
void BtSettingsSupervisor::onLine(const BtEvent& event)
{
    if (isAsking()) {
        identity_.onLine(event);
    } else if (action() == ReconcileAction::AwaitReply) {
        reconciler_.onEvent(event);
    }
}

// uses-cert: stamp GOLD 19D0-F836-597B-DFB6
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

// uses-cert: stamp GOLD 3A0C-5C72-3A20-95ED
void BtSettingsSupervisor::markSent(core::Instant<core::ms> now) noexcept
{
    if (isAsking()) {
        identity_.markSent();
    } else {
        reconciler_.markSent();
    }
    since_ = now;
}

// uses-cert: stamp GOLD 3FFA-FBF7-3B44-71DE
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

// uses-cert: stamp GOLD 3DC7-26B0-82D9-8648
ReconcileAction BtSettingsSupervisor::action() const noexcept
{
    return isAsking() ? identity_.action() : reconciler_.action();
}

// uses-cert: stamp GOLD 1541-2ECA-1789-572D
ReconcileFailure BtSettingsSupervisor::failure() const noexcept
{
    return isAsking() ? ReconcileFailure::None : reconciler_.failure();
}

// uses-cert: stamp GOLD 8441-4D04-28A5-24F3
std::string_view BtSettingsSupervisor::lineToSend() const noexcept
{
    return isAsking() ? identity_.lineToSend() : reconciler_.lineToSend();
}

// uses-cert: stamp GOLD 6541-065E-0702-DD85
bool BtSettingsSupervisor::isHeld() const noexcept
{
    return clock_ == DspClock::Absent && action() == ReconcileAction::Send;
}

// uses-cert: stamp GOLD 8587-87C7-4029-54F4
void BtSettingsSupervisor::giveUp(core::Instant<core::ms> now) noexcept
{
    reconciler_.onTimeout();
    backoff_.grow();
    since_ = now;
}

// uses-cert: stamp GOLD 09B2-424E-98CC-C8BA
bool BtSettingsSupervisor::isAsking() const noexcept
{
    return identity_.action() != ReconcileAction::Done;
}

}  // namespace bt1058
