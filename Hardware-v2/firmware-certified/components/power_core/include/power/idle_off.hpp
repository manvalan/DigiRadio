// uses-cert: stamp-file GOLD A4E8-32AD-B1BB-EABA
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
// uses-cert: stamp GOLD 0B93-20CE-8A03-AA01
struct IdleInputs {
    /// What the radio is doing now.
    ListeningReadings readings;
    /// Time nobody has been listening on battery.
    core::Delay<core::ms> idleFor;
    /// Whether the rule switches anything off.
    IdleOffRule rule{kIdleOffEnabled};
};

/// Off, Starting, Listening or Idle. An unknown speaker always counts as
/// listening; otherwise a standby output is not listened to.
[[nodiscard]] ListeningState judgeListening(const IdleInputs& inputs) noexcept;

/// SwitchOff only with the rule Enabled, on battery, idle for at least
/// kIdleOffDelay.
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
// uses-cert: stamp GOLD 62C0-9C71-8168-3600
class IdleOffPolicy {
public:
    /// With the rule Disabled no idle period is counted.
    // uses-cert: stamp GOLD 5778-5608-AD3B-8884
    explicit IdleOffPolicy(IdleOffRule rule = kIdleOffEnabled) noexcept
        : rule_{rule}
    {
    }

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
    /// Time of the idle period, started by the first idle reading.
    [[nodiscard]] core::Delay<core::ms> idleFor(
        core::Instant<core::ms> now) noexcept;

    IdleOffRule rule_;
    std::optional<core::Instant<core::ms>> idleSince_;
    /// What the period already asked.
    IdleVerdict asked_{IdleVerdict::Keep};
    IdleStep step_{ListeningState::Off, IdleVerdict::Keep};
};

}  // namespace power
