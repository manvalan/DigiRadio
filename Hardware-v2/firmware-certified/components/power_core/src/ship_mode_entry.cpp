// uses-cert: stamp-file GOLD F9DB-6B74-1292-8F5C
/// @file
/// The steps of the battery shutdown.

#include "power/ship_mode_entry.hpp"

#include "power/ship_mode_constants.hpp"

namespace power {

namespace {

/// The step a state is at, for the trace.
// uses-cert: stamp GOLD F2F3-F0E0-710A-1C7A
ShipStep stepOf(ShipState state) noexcept
{
    switch (state) {
    case ShipState::Delaying:
        return ShipStep::Delay;
    case ShipState::Armed:
        return ShipStep::Disable;
    case ShipState::Waiting:
        return ShipStep::Wait;
    case ShipState::Retrying:
        return ShipStep::Retry;
    default:
        return ShipStep::ReadInput;
    }
}

/// Whether the BATFET may already be off in this state.
// uses-cert: stamp GOLD 98FC-9FC4-A9DB-7842
bool batfetMayBeOff(ShipState state) noexcept
{
    return state == ShipState::Waiting || state == ShipState::Retrying;
}

}  // namespace

// uses-cert: stamp GOLD F6A9-5C20-0875-446E
void ShipModeEntry::step(core::Instant<core::ms> now)
{
    switch (state_) {
    case ShipState::Idle:
        stepIdle(now);
        return;
    case ShipState::Refused:
        if (ports_.charger.readInput() == VbusPresence::Present) {
            state_ = ShipState::Idle;
            times_ = {};
        }
        return;
    case ShipState::Cancelled:
        return;
    case ShipState::Retrying:
        stepRetry(now);
        return;
    default:
        stepCharger(now);
    }
}

// uses-cert: stamp GOLD 4AE8-EC9C-6691-12EA
void ShipModeEntry::stepIdle(core::Instant<core::ms> now)
{
    if (!sensors_.battery.holdsAnalog()) {
        times_ = {};
        return;
    }
    if (!times_.critical) {
        times_.critical = now;
    }
    if (!gatesOpen(now) || !inputGone(now)) {
        return;
    }
    const auto bits = ports_.charger.readShipBits();
    trace_ = ShutdownTrace{.before = bits.value_or(ShipBits{0}),
                           .after = bits.value_or(ShipBits{0})};
    if (!bits) {
        finish(ShipState::Refused, ShipStep::ReadInput, now);
        return;
    }
    // The trace comes before any write to the charger.
    state_ = ShipState::Delaying;
    trace_.state = state_;
    traceNow(now);
}

// uses-cert: stamp GOLD E7B1-06DF-8D72-0B2C
bool ShipModeEntry::gatesOpen(core::Instant<core::ms> now) const
{
    const bool longEnough = times_.critical &&
        now - *times_.critical >= kShipAfterCritical;
    const bool trialStart = sensors_.trial.onTrial() &&
        now.fromOrigin() < kShipTrialGate;
    return longEnough && !sensors_.update.inProgress() && !trialStart;
}

// uses-cert: stamp GOLD D5FD-E0D1-C999-6CF6
bool ShipModeEntry::inputGone(core::Instant<core::ms> now)
{
    const auto input = ports_.charger.readInput();
    if (input != VbusPresence::Absent) {
        times_.inputGone.reset();
        return false;
    }
    if (!times_.inputGone) {
        times_.inputGone = now;
        return false;
    }
    return now - *times_.inputGone >= kShipInputRecheck;
}

// uses-cert: stamp GOLD 5467-D7E3-9A78-BECE
bool ShipModeEntry::inputStillGone(core::Instant<core::ms> now)
{
    const auto input = ports_.charger.readInput();
    if (input == VbusPresence::Absent) {
        return true;
    }
    if (!input) {
        finish(ShipState::Refused, stepOf(state_), now);
        return false;
    }
    trace_.vbus = VbusPresence::Present;
    if (batfetMayBeOff(state_)) {
        static_cast<void>(ports_.charger.enableBatfet());
    }
    finish(ShipState::Cancelled, ShipStep::Cancel, now);
    return false;
}

// uses-cert: stamp GOLD 9B4C-EB35-D0B4-F3B7
void ShipModeEntry::stepCharger(core::Instant<core::ms> now)
{
    if (!inputStillGone(now)) {
        return;
    }
    if (state_ == ShipState::Delaying) {
        if (!ports_.charger.armDelay(ShipDelay::Delayed)) {
            finish(ShipState::Refused, ShipStep::Delay, now);
            return;
        }
        state_ = ShipState::Armed;
    } else if (state_ == ShipState::Armed) {
        cutBatfet(now);
    } else if (now - *times_.wait >= kShipWait) {
        state_ = ShipState::Retrying;
        times_.wait.reset();
    }
}

// uses-cert: stamp GOLD 6F54-D551-9D70-BEC6
void ShipModeEntry::cutBatfet(core::Instant<core::ms> now)
{
    const bool off = ports_.charger.disableBatfet().has_value();
    state_ = off ? ShipState::Waiting : ShipState::Retrying;
    times_.wait = off ? std::optional{now} : std::nullopt;
}

// uses-cert: stamp GOLD BFB5-1001-F8D5-31E1
void ShipModeEntry::stepRetry(core::Instant<core::ms> now)
{
    if (!inputStillGone(now)) {
        return;
    }
    if (times_.wait) {
        if (now - *times_.wait >= kShipRetryWait) {
            finish(ShipState::Refused, ShipStep::Retry, now);
        }
        return;
    }
    times_.wait = now;
    const bool cut = ports_.charger.armDelay(ShipDelay::Immediate) &&
        ports_.charger.disableBatfet();
    if (!cut) {
        finish(ShipState::Refused, ShipStep::Retry, now);
    }
}

// uses-cert: stamp GOLD 95A2-B65D-F31C-4454
void ShipModeEntry::finish(
    ShipState final, ShipStep at, core::Instant<core::ms> now)
{
    state_ = final;
    trace_.state = final;
    trace_.step = at;
    trace_.after = ports_.charger.readShipBits().value_or(trace_.after);
    traceNow(now);
}

// uses-cert: stamp GOLD 3EC8-FEDC-9AE5-9665
void ShipModeEntry::traceNow(core::Instant<core::ms> now)
{
    trace_.sinceBoot = core::truncateTo<core::s>(now.fromOrigin());
    // A failed write does not stop the shutdown: the cell comes first.
    static_cast<void>(ports_.trace.record(trace_));
}

}  // namespace power
