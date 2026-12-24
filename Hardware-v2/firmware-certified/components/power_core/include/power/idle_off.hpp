// uses-cert: stamp-file GOLD 4A63-3113-07F2-D0E2
/// @file
/// The one rule of the idle switch-off: who listens, and for how long
/// nobody has.
#pragma once

#include <optional>

#include "core/point.hpp"
#include "power/listening_constants.hpp"
#include "power/listening_types.hpp"

namespace power {

/// Everything the decision is taken on.
// uses-cert: stamp GOLD D696-A488-77A3-1E1B
struct IdleInputs {
    /// What the radio is doing now.
    ListeningReadings readings;
    /// Time since the analog domain was powered.
    core::Delay<core::ms> sinceOn;
    /// Time nobody has been listening on battery.
    core::Delay<core::ms> idleFor;
    /// Whether TOSLINK counts on battery.
    ToslinkRule toslink{kToslinkCountsOnBattery};
};

/// Off, Starting, Listening or Idle. A standby output is not listened to;
/// an unknown speaker is, for kListenGrace after the power-on.
[[nodiscard]] ListeningState judgeListening(const IdleInputs& inputs) noexcept;

/// SwitchOff only on battery, idle for at least kIdleOffDelay.
[[nodiscard]] IdleVerdict decideIdle(const IdleInputs& inputs) noexcept;

/// What one observation found.
// uses-cert: stamp GOLD 1957-EE36-BE0C-C99F
struct IdleStep {
    /// Where the listening stands.
    ListeningState state;
    /// SwitchOff once for each idle period.
    IdleVerdict verdict;
};

/// Keeps the times of the idle rule, and nothing else.
// uses-cert: stamp GOLD 8F61-C5AB-63D3-46F7
class IdleOffPolicy {
public:
    /// Notes the readings of this moment. Listening, USB and a domain not
    /// on end the idle period; a clock gone back starts it again.
    void observe(
        const ListeningReadings& readings, core::Instant<core::ms> now);

    /// What the last observation found; SwitchOff only for the one that
    /// asked it.
    // uses-cert: stamp GOLD F233-2F0B-E115-42CF
    [[nodiscard]] IdleStep step() const noexcept { return step_; }

    /// Time left of the idle period; none when none is counting or it has
    /// already asked for the switch-off.
    [[nodiscard]] std::optional<core::Delay<core::ms>> remaining(
        core::Instant<core::ms> now) const noexcept;

    /// Ends the idle period: a person asked to listen.
    void restart() noexcept;

private:
    /// Time since the domain was seen powered; forgotten once it is off.
    [[nodiscard]] core::Delay<core::ms> sinceOn(
        AnalogState analog, core::Instant<core::ms> now) noexcept;

    /// Time of the idle period, started by the first idle reading.
    [[nodiscard]] core::Delay<core::ms> idleFor(
        core::Instant<core::ms> now) noexcept;

    std::optional<core::Instant<core::ms>> onSince_;
    std::optional<core::Instant<core::ms>> idleSince_;
    /// What the period already asked.
    IdleVerdict asked_{IdleVerdict::Keep};
    IdleStep step_{ListeningState::Off, IdleVerdict::Keep};
};

}  // namespace power
