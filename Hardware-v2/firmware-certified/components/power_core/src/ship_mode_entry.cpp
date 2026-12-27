// uses-cert: stamp-file GOLD E286-4BCD-2268-DB6B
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

// uses-cert: stamp GOLD BDE4-50AB-C4B3-91D5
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

// uses-cert: stamp GOLD BE0E-292E-B0C6-1144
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
        note(ShipState::Refused, ShipStep::ReadInput, now);
        return;
    }
    // The trace comes before any write to the charger.
    state_ = ShipState::Delaying;
    trace_.state = state_;
    traceNow(now);
}

// uses-cert: stamp GOLD 5FC5-BCF0-425A-132B
bool ShipModeEntry::gatesOpen(core::Instant<core::ms> now) const
{
    const bool longEnough = times_.critical &&
        now - *times_.critical >= kShipAfterCritical;
    const bool trialStart = sensors_.trial.onTrial() &&
        now.fromOrigin() < kShipTrialGate;
    return longEnough && !sensors_.update.inProgress() && !trialStart;
}

// uses-cert: stamp GOLD 1907-CD24-2B08-8405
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

// uses-cert: stamp GOLD CF6F-EEFA-94EF-342B
bool ShipModeEntry::inputStillGone(core::Instant<core::ms> now)
{
    const auto input = ports_.charger.readInput();
    if (input == VbusPresence::Absent) {
        return true;
    }
    if (!input) {
        note(ShipState::Refused, stepOf(state_), now);
        return false;
    }
    trace_.vbus = VbusPresence::Present;
    if (batfetMayBeOff(state_)) {
        static_cast<void>(ports_.charger.enableBatfet());
    }
    note(ShipState::Cancelled, ShipStep::Cancel, now);
    return false;
}

// uses-cert: stamp GOLD EA41-2A56-F9E6-A4C2
void ShipModeEntry::stepCharger(core::Instant<core::ms> now)
{
    if (!inputStillGone(now)) {
        return;
    }
    if (state_ == ShipState::Delaying) {
        if (!ports_.charger.armDelay(ShipDelay::Delayed)) {
            note(ShipState::Refused, ShipStep::Delay, now);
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

// uses-cert: stamp GOLD 59F3-4130-AFB0-7D7C
void ShipModeEntry::cutBatfet(core::Instant<core::ms> now)
{
    if (!ports_.charger.disableBatfet()) {
        state_ = ShipState::Retrying;
        times_.wait.reset();
        return;
    }
    times_.wait = now;
    // After a cut that ends the board this trace is the only proof of it.
    note(ShipState::Waiting, ShipStep::Wait, now);
}

// uses-cert: stamp GOLD C255-E466-2769-2699
void ShipModeEntry::stepRetry(core::Instant<core::ms> now)
{
    if (!inputStillGone(now)) {
        return;
    }
    if (times_.wait) {
        if (now - *times_.wait >= kShipRetryWait) {
            note(ShipState::Refused, ShipStep::Retry, now);
        }
        return;
    }
    times_.wait = now;
    const bool cut = ports_.charger.armDelay(ShipDelay::Immediate) &&
        ports_.charger.disableBatfet();
    if (!cut) {
        note(ShipState::Refused, ShipStep::Retry, now);
        return;
    }
    // One trace after a cut: the first cut may have written it already.
    if (trace_.state != ShipState::Waiting) {
        note(ShipState::Retrying, ShipStep::Retry, now);
    }
}

// uses-cert: stamp GOLD 80DB-146B-9DAD-782E
void ShipModeEntry::note(
    ShipState state, ShipStep at, core::Instant<core::ms> now)
{
    state_ = state;
    trace_.state = state;
    trace_.step = at;
    trace_.after = ports_.charger.readShipBits().value_or(trace_.after);
    traceNow(now);
}

// uses-cert: stamp GOLD 3D11-F3DB-806C-D983
void ShipModeEntry::traceNow(core::Instant<core::ms> now)
{
    trace_.sinceBoot = core::truncateTo<core::s>(now.fromOrigin());
    // A failed write does not stop the shutdown: the cell comes first.
    static_cast<void>(ports_.trace.record(trace_));
}

}  // namespace power
