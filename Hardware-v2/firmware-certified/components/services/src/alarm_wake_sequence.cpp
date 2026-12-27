// uses-cert: stamp-file GOLD 353D-ADD6-7906-96F1
/// @file
/// The wake sequence of an alarm.

#include "svc/alarm_wake_sequence.hpp"

#include <utility>

#include "svc/alarm_wake_constants.hpp"

namespace svc {

namespace {

/// What a phase looks like from outside.
// uses-cert: stamp GOLD 6ED6-2A84-6BAD-7050
WakeProgress progressOf(WakePhase phase)
{
    switch (phase) {
    case WakePhase::Idle:
        return WakeProgress::Idle;
    case WakePhase::Ringing:
        return WakeProgress::Ringing;
    case WakePhase::Closing:
        return WakeProgress::Closing;
    default:
        return WakeProgress::Waking;
    }
}

/// What holds the sound and ends a wake at once.
// uses-cert: stamp GOLD 11FE-ECBA-46CB-5A47
std::optional<AlarmOutcome> endingHold(const IWakeSound& sound)
{
    if (sound.holds(WakeHold::Ota) || sound.holds(WakeHold::Restart)) {
        return AlarmOutcome::SkippedBusy;
    }
    if (sound.holds(WakeHold::Stopping)) {
        return AlarmOutcome::WakeRefused;
    }
    return std::nullopt;
}

}  // namespace

// uses-cert: stamp GOLD F5DE-C566-EAF3-F562
WakeSequence::WakeSequence(const WakePorts& ports) noexcept
    : arrival_(ports.power.supply, ports.power.sound),
      opening_({ports.output.ramp, ports.output.volume, ports.power.sound,
                ports.output.wake}),
      station_(ports.station, ports.power.sound),
      closing_({ports.output.standby, ports.output.volume,
                ports.output.chosen, ports.power.supply}),
      sound_(ports.power.sound), journal_(ports.journal)
{
}

// uses-cert: stamp GOLD DAC8-35C1-779F-DC3F
void WakeSequence::begin(const DueAlarm& due, core::Instant<core::ms> now)
{
    if (run_.phase == WakePhase::Idle) {
        run_.memo = {.wasStandby = sound_.holds(WakeHold::Standby)};
    }
    run_.due.emplace(due);
    run_.phase = WakePhase::Supply;
    run_.memo.ring = AlarmOutcome::Started;
    run_.began = now;
    run_.since = now;
}

// uses-cert: stamp GOLD 066B-E21D-F5AA-0A96
WakeProgress WakeSequence::advance(core::Instant<core::ms> now)
{
    if (run_.phase == WakePhase::Closing) {
        closing_.advance(now);
        if (closing_.done()) {
            run_.phase = WakePhase::Idle;
        }
    } else if (progressOf(run_.phase) == WakeProgress::Waking) {
        turn(now);
    }
    return progressOf(run_.phase);
}

// uses-cert: stamp GOLD 9600-FD6C-F600-9E93
void WakeSequence::close(core::Instant<core::ms> now)
{
    const WakeProgress progress = progressOf(run_.phase);
    if (progress == WakeProgress::Idle
        || progress == WakeProgress::Closing) {
        return;
    }
    shut({true, run_.memo.restoresVolume(), run_.memo.powered}, now);
}

// uses-cert: stamp GOLD 5E72-D05C-EE92-8C4E
void WakeSequence::cancel() noexcept
{
    run_.phase = WakePhase::Idle;
}

// uses-cert: stamp GOLD 3EB4-E3AA-D362-D76C
void WakeSequence::turn(core::Instant<core::ms> now)
{
    if (const auto ended = veto(now)) {
        fail(*ended, now);
        return;
    }
    const auto done = run({run_.due->entry.alarm.spec().station, now,
                           now - run_.since, run_.memo.ring});
    if (!done) {
        fail(done.error(), now);
    } else if (*done != WakeStep::Again) {
        move(*done, now);
    }
}

// uses-cert: stamp GOLD 86C5-7932-87FA-3645
std::optional<AlarmOutcome> WakeSequence::veto(
    core::Instant<core::ms> now) const
{
    if (const auto held = endingHold(sound_)) {
        return held;
    }
    if (run_.phase > WakePhase::Settle
        && arrival_.supply() == WakeSupplyState::Off) {
        return AlarmOutcome::AnalogOff;
    }
    if (now - run_.began < kAlarmWakeBudget) {
        return std::nullopt;
    }
    return run_.phase == WakePhase::Tune ? AlarmOutcome::Timeout
                                         : AlarmOutcome::AudioFailed;
}

// uses-cert: stamp GOLD 6B9B-9C4D-A695-D287
WakeResult WakeSequence::run(const WakeTurn& turn)
{
    if (run_.phase <= WakePhase::Program) {
        return arrival_.advance(run_.phase, turn);
    }
    if (run_.phase <= WakePhase::Wake) {
        return opening_.advance(run_.phase, turn);
    }
    return station_.advance(run_.phase, turn);
}

// uses-cert: stamp GOLD CDE5-32C0-EA8F-99F6
void WakeSequence::move(WakeStep step, core::Instant<core::ms> now)
{
    run_.memo.note(run_.phase, step);
    run_.phase = static_cast<WakePhase>(std::to_underlying(run_.phase) + 1);
    run_.since = now;
    if (run_.phase == WakePhase::Ringing) {
        record(run_.memo.ring);
    }
}

// uses-cert: stamp GOLD E706-8486-EE9B-5356
void WakeSequence::fail(AlarmOutcome outcome, core::Instant<core::ms> now)
{
    record(outcome);
    const WakeMemo& memo = run_.memo;
    const bool quiet = memo.woke && (memo.powered || memo.wasStandby);
    shut({quiet, memo.restoresVolume(), memo.powered}, now);
}

/// The alarm rings the same when the journal cannot be written.
// uses-cert: stamp GOLD 8838-2B8D-89C2-F70C
void WakeSequence::record(AlarmOutcome outcome)
{
    static_cast<void>(journal_.record(
        {run_.due->entry.id, run_.due->minute, outcome}));
}

// uses-cert: stamp GOLD BBBA-9783-21F3-3BB4
void WakeSequence::shut(const ClosingPlan& plan, core::Instant<core::ms> now)
{
    closing_.start(plan, now);
    run_.phase = closing_.done() ? WakePhase::Idle : WakePhase::Closing;
}

}  // namespace svc
