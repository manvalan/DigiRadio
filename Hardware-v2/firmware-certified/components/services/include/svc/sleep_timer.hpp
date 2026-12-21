// uses-cert: stamp-file GOLD 74AF-B29C-9E0C-881E
/// @file
/// Countdown to standby, with a fade out at its end.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>

namespace svc {

/// Why a sleep was not started.
enum class SleepError : std::uint8_t { OutOfRange };

/// What the radio has to do for the sleep.
enum class SleepAction : std::uint8_t { Nothing, FadeOut, Standby };

/// The action of one tick and its volume change in dB, 0 or negative.
// uses-cert: stamp GOLD 8663-2EB7-43CF-BCFC
struct SleepStep {
    SleepAction action;
    int attenuationDb;

    /// Same action and attenuation.
    bool operator==(const SleepStep&) const = default;
};

/// Counts down to standby on a millisecond clock that may wrap at 2^32.
// uses-cert: stamp GOLD 40EA-1E17-310A-0101
class SleepTimer {
public:
    /// Starts, or restarts, a sleep of 1 to kMaxSleepMinutes minutes. A
    /// refused request leaves the timer as it was.
    [[nodiscard]] std::expected<void, SleepError> start(
        std::uint32_t minutes, std::uint32_t nowMs);

    /// Stops the sleep, also during the fade out. Restoring the volume is
    /// up to the caller.
    void cancel() noexcept;

    /// What to do now. Standby is answered once, then the timer is stopped.
    [[nodiscard]] SleepStep tick(std::uint32_t nowMs);

    /// Whether a sleep is running.
    [[nodiscard]] bool active() const noexcept;

private:
    /// A running sleep.
    // uses-cert: stamp GOLD D655-197B-3ED7-C2B1
    struct Countdown {
        std::uint32_t startMs;
        std::uint32_t durationMs;
    };

    /// The step while time is left: the fade out in the last part.
    [[nodiscard]] static SleepStep stepBeforeEnd(std::uint32_t remainingMs);

    std::optional<Countdown> countdown_;
};

}  // namespace svc
