// uses-cert: stamp-file GOLD 348E-133E-D9B2-933B
/// @file
/// What is known of the low battery, and the hold it puts on the analog
/// power-on.
#pragma once

#include <atomic>
#include <cstdint>

namespace power {

/// Level of the battery while the board runs on it alone.
enum class BatteryState : std::uint8_t {
    /// The gauge or the input was not read.
    Unknown,
    /// Nothing to report; also whenever the input is present.
    Normal,
    /// Low: a warning only.
    Low,
    /// Critical: the analog domain is shut down and stays down.
    Critical,
};

/// The last state, written by the task that polls the chips and read by
/// whoever asks to power the analog domain on.
// uses-cert: stamp GOLD 87E2-2CEE-20FE-5DF4
class BatteryLatch {
public:
    /// Records the state of the latest round.
    // uses-cert: stamp GOLD E2FE-6E7F-62B5-851A
    void note(BatteryState state) noexcept { state_ = state; }

    /// Whether the analog domain may not be powered on.
    // uses-cert: stamp GOLD 43DF-D41C-657C-B4D7
    [[nodiscard]] bool holdsAnalog() const noexcept
    {
        return state_ == BatteryState::Critical;
    }

private:
    std::atomic<BatteryState> state_{BatteryState::Unknown};
};

}  // namespace power
