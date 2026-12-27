// uses-cert: stamp-file GOLD 69BF-0172-1CF3-CD7C
/// @file
/// The wake sequence of an alarm, from standby or from off, and its closing.
#pragma once

#include <cstdint>
#include <optional>

#include "core/point.hpp"
#include "svc/alarm_journal_port.hpp"
#include "svc/alarm_trigger.hpp"
#include "svc/alarm_wake_arrival.hpp"
#include "svc/alarm_wake_closing.hpp"
#include "svc/alarm_wake_opening.hpp"
#include "svc/alarm_wake_station.hpp"

namespace svc {

/// The supply and what the DSP says.
// uses-cert: stamp GOLD 2938-070A-4825-769E
struct WakePowerPorts {
    IWakeSupply& supply;
    const IWakeSound& sound;
};

/// What changes the output.
// uses-cert: stamp GOLD BAF6-BDFE-BB61-0213
struct WakeOutputPorts {
    IVolume& volume;
    const IChosenVolume& chosen;
    IStandby& standby;
    IResumeRamp& ramp;
    IAlarmWake& wake;
};

/// Every port of the sequence. All of them must outlive it.
// uses-cert: stamp GOLD 842E-6112-7DA1-57AF
struct WakePorts {
    WakePowerPorts power;
    WakeOutputPorts output;
    WakeStationPorts station;
    /// Where each outcome is written.
    IAlarmJournal& journal;
};

/// What the sequence is doing.
enum class WakeProgress : std::uint8_t { Idle, Waking, Ringing, Closing };

/// Passes 1 to 7 of the sequence, one phase at most for each round, then
/// the closing, one call for each round. Every end of a wake writes one
/// outcome, once. A wake that ends with no sound gives back the radio the
/// alarm powered. It runs on one task.
// uses-cert: stamp GOLD A32E-780F-D7A4-7C5E
class WakeSequence final {
public:
    /// The ports must outlive this.
    explicit WakeSequence(const WakePorts& ports) noexcept;

    /// Starts the wake of that alarm. What was before is noted only when no
    /// alarm is under way, so a second one keeps it, with the power-on of
    /// the first: a closing half done is dropped. Over a ringing alarm the
    /// volume drops to the start of the ramp and climbs again.
    void begin(const DueAlarm& due, core::Instant<core::ms> now);

    /// One round.
    WakeProgress advance(core::Instant<core::ms> now);

    /// The alarm is over: standby, then off if it was off, or else the
    /// chosen volume.
    void close(core::Instant<core::ms> now);

    /// A person took the sound, or the supply went off: the alarm asks
    /// nothing more, and hands over the power-on it holds.
    void cancel() noexcept;

private:
    /// The alarm under way and what was before it.
    // uses-cert: stamp GOLD 3172-AC26-CC8D-DD26
    struct Run {
        std::optional<DueAlarm> due{};
        WakePhase phase{WakePhase::Idle};
        core::Instant<core::ms> began{core::Delay<core::ms>{0}};
        core::Instant<core::ms> since{core::Delay<core::ms>{0}};
        WakeMemo memo{};
    };

    /// One round of the current phase.
    void turn(core::Instant<core::ms> now);

    /// What ends the wake whatever its phase.
    [[nodiscard]] std::optional<AlarmOutcome> veto(
        core::Instant<core::ms> now) const;

    /// Gives the phase to the part that has it.
    [[nodiscard]] WakeResult run(const WakeTurn& turn);

    void move(WakeStep step, core::Instant<core::ms> now);
    void fail(AlarmOutcome outcome, core::Instant<core::ms> now);
    void record(AlarmOutcome outcome);
    void shut(const ClosingPlan& plan, core::Instant<core::ms> now);

    WakeArrival arrival_;
    WakeOpening opening_;
    WakeStation station_;
    WakeClosing closing_;
    const IWakeSound& sound_;
    IAlarmJournal& journal_;
    Run run_{};
};

}  // namespace svc
