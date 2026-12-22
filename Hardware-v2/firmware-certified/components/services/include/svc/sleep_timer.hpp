// uses-cert: stamp-file GOLD CB0D-81F2-6660-DE94
/// @file
/// Countdown to standby, with a fade out at its end.
#pragma once

#include <cstdint>
#include <optional>

#include "core/bounded.hpp"
#include "core/point.hpp"
#include "core/units.hpp"
#include "svc/sleep_constants.hpp"

namespace svc {

/// Lengths a sleep can have.
// uses-cert: stamp GOLD 5DDA-828B-4AF8-6ECD
struct SleepRange {
    /// The shortest sleep.
    static constexpr core::Delay<minute> kMin = kMinSleep;
    /// The longest sleep.
    static constexpr core::Delay<minute> kMax = kMaxSleep;
};

/// Length of a sleep.
using SleepMinutes = core::Bounded<core::Delay<minute>, SleepRange>;

/// What the radio has to do for the sleep.
enum class SleepAction : std::uint8_t { Nothing, FadeOut, Standby };

/// The action of one tick and its volume change, 0 dB or negative.
// uses-cert: stamp GOLD 4CA5-7FC5-395A-B6CF
struct SleepStep {
    SleepAction action;
    core::Level<core::dB> attenuation;

    /// Same action and attenuation.
    bool operator==(const SleepStep&) const = default;
};

/// Counts down to standby on the monotonic clock.
// uses-cert: stamp GOLD 4143-4F57-ADFD-734C
class SleepTimer {
public:
    /// Starts, or restarts, a sleep.
    void start(SleepMinutes length, core::Instant<core::ms> now) noexcept;

    /// Stops the sleep, also during the fade out. Restoring the volume is
    /// up to the caller.
    void cancel() noexcept;

    /// What to do now. Standby is answered once, then the timer is stopped.
    [[nodiscard]] SleepStep tick(core::Instant<core::ms> now);

    /// Whether a sleep is running.
    [[nodiscard]] bool active() const noexcept;

private:
    /// A running sleep.
    // uses-cert: stamp GOLD 50FA-9984-0E80-7674
    struct Countdown {
        core::Instant<core::ms> start;
        core::Delay<core::ms> duration;
    };

    /// The step while time is left: the fade out in the last part.
    [[nodiscard]] static SleepStep stepBeforeEnd(
        core::Delay<core::ms> remaining);

    std::optional<Countdown> countdown_;
};

}  // namespace svc
