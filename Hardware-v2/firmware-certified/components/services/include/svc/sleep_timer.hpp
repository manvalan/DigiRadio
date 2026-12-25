// uses-cert: stamp-file GOLD 7A0A-0E9A-F6CF-0B95
/// @file
/// Countdown to the switch-off, with a fade out at its end.
#pragma once

#include <cstdint>
#include <optional>
#include <variant>

#include "core/bounded.hpp"
#include "core/point.hpp"
#include "core/units.hpp"
#include "svc/sleep_constants.hpp"
#include "svc/sleep_fade.hpp"

namespace svc {

/// Lengths a sleep can have.
// uses-cert: stamp GOLD EB13-F3B4-AB71-8098
struct SleepRange {
    /// The shortest sleep.
    static constexpr core::Delay<minute> kMin = kMinSleep;
    /// The longest sleep.
    static constexpr core::Delay<minute> kMax = kMaxSleep;
};

/// Length of a sleep.
using SleepMinutes = core::Bounded<core::Delay<minute>, SleepRange>;

/// Nothing to do on this tick.
// uses-cert: stamp GOLD E690-64DC-475B-5343
struct NoStep {
    /// There is only one.
    bool operator==(const NoStep&) const = default;
};

/// The volume has to be that far down the fade out.
// uses-cert: stamp GOLD FE51-793F-A3F2-BDD0
struct FadeStep {
    FadeProgress progress;

    /// Same progress.
    bool operator==(const FadeStep&) const = default;
};

/// The time is up.
// uses-cert: stamp GOLD 4E4F-884F-B984-046E
struct EndStep {
    /// There is only one.
    bool operator==(const EndStep&) const = default;
};

/// What one tick asks for.
using SleepStep = std::variant<NoStep, FadeStep, EndStep>;

/// Counts down to the switch-off on the monotonic clock.
// uses-cert: stamp GOLD E5F2-2732-D94C-41E8
class SleepTimer {
public:
    /// Starts, or restarts, a sleep.
    void start(SleepMinutes length, core::Instant<core::ms> now) noexcept;

    /// Stops the sleep, also during the fade out. Restoring the volume is
    /// up to the caller.
    void cancel() noexcept;

    /// What to do now. The end is answered once, then the timer is stopped.
    [[nodiscard]] SleepStep tick(core::Instant<core::ms> now);

    /// Whether a sleep is running.
    [[nodiscard]] bool active() const noexcept;

    /// The time left of the running sleep, never below zero.
    [[nodiscard]] std::optional<core::Delay<core::ms>> remaining(
        core::Instant<core::ms> now) const;

    /// The length asked of the running sleep; zero with none.
    [[nodiscard]] core::Delay<minute> chosen() const noexcept;

private:
    /// A running sleep.
    // uses-cert: stamp GOLD 9FCF-214D-71BE-16F9
    struct Countdown {
        core::Instant<core::ms> start;
        core::Delay<minute> length;
    };

    /// The time left of that sleep; an instant before its start counts as
    /// the start.
    [[nodiscard]] static core::Delay<core::ms> timeLeft(
        const Countdown& countdown, core::Instant<core::ms> now);

    /// The step while time is left: the fade out in the last part.
    [[nodiscard]] static SleepStep stepBeforeEnd(
        core::Delay<core::ms> remaining);

    std::optional<Countdown> countdown_;
};

}  // namespace svc
