// uses-cert: stamp-file GOLD 528B-8E85-DAFC-6874
/// @file
/// Countdown to standby, with a fade out at its end.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>

namespace svc {

/// Why a sleep was not started.
enum class SleepError : std::uint8_t { OutOfRange };

/// Counts down to standby on a millisecond clock that may wrap at 2^32.
// uses-cert: stamp GOLD 57F3-A9C4-49EA-CDA0
class SleepTimer {
public:
    /// Starts, or restarts, a sleep of 1 to kMaxSleepMinutes minutes. A
    /// refused request leaves the timer as it was.
    [[nodiscard]] std::expected<void, SleepError> start(
        std::uint32_t minutes, std::uint32_t nowMs);

    /// Whether a sleep is running.
    [[nodiscard]] bool active() const noexcept;

private:
    /// A running sleep.
    // uses-cert: stamp GOLD D655-197B-3ED7-C2B1
    struct Countdown {
        std::uint32_t startMs;
        std::uint32_t durationMs;
    };

    std::optional<Countdown> countdown_;
};

}  // namespace svc
