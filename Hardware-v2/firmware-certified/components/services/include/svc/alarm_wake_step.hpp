// uses-cert: stamp-file GOLD 137A-4744-C2B0-2A9E
/// @file
/// What one round of the wake sequence is given and answers.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>

#include "core/point.hpp"
#include "core/quantity.hpp"
#include "core/units.hpp"
#include "svc/alarm_journal.hpp"
#include "svc/station.hpp"

namespace svc {

/// Where the sequence is; the order is the one of the passes. Passes 1 and
/// 2 are Supply and Settle, 3 is Program, 4 Resume, 5 Volume, 6 Wake and 7
/// Source and Tune. Pass 8, the ramp, is the session of the alarm.
enum class WakePhase : std::uint8_t {
    Idle,
    Supply,
    Settle,
    Program,
    Resume,
    Volume,
    Wake,
    Source,
    Tune,
    Ringing,
    Closing,
};

/// A phase is asked again at the next round, or is over; some phases say
/// also what they did.
enum class WakeStep : std::uint8_t {
    Again,
    Next,
    /// Over, and the alarm switched the supply on.
    Powered,
    /// Over, with the beep in place of the station.
    Beep,
    /// Over, with the beep because the station is no longer stored.
    BeepForGone,
};

/// The step, or the outcome that ends the sequence with no sound.
using WakeResult = std::expected<WakeStep, AlarmOutcome>;

/// One round of one phase.
// uses-cert: stamp GOLD 596C-EABE-1751-E774
struct WakeTurn {
    /// The station of the alarm; none means the beep.
    const std::optional<TuneTarget>& target;
    /// The time of the round.
    core::Instant<core::ms> now;
    /// The time spent in the phase.
    core::Delay<core::ms> waited;
    /// What rings, as far as the phases before chose it.
    AlarmOutcome ring;
};

/// What an alarm under way remembers to undo itself and to tell its end.
// uses-cert: stamp GOLD CADE-9160-6EF0-74C7
struct WakeMemo {
    /// The radio was in standby before.
    bool wasStandby{false};
    /// The alarm switched the supply on.
    bool powered{false};
    /// The wake is done: the output is the alarm's.
    bool woke{false};
    /// What rings.
    AlarmOutcome ring{AlarmOutcome::Started};

    /// Whether closing sets the chosen volume back: only on a radio the
    /// alarm woke and leaves on. One it switches off is not kept waiting.
    // uses-cert: stamp GOLD F2A8-8FF0-EDC8-55A2
    [[nodiscard]] bool restoresVolume() const noexcept
    {
        return woke && !powered;
    }

    /// Takes what a phase that is over did.
    // uses-cert: stamp GOLD AEA0-73BD-062D-19C3
    void note(WakePhase phase, WakeStep step) noexcept
    {
        powered = powered || step == WakeStep::Powered;
        woke = woke || phase == WakePhase::Wake;
        if (step == WakeStep::Beep) {
            ring = AlarmOutcome::BeepFallback;
        } else if (step == WakeStep::BeepForGone) {
            ring = AlarmOutcome::StationGone;
        }
    }
};

}  // namespace svc
