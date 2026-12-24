// uses-cert: stamp-file GOLD EF3E-EF47-007A-D0B3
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
// uses-cert: stamp GOLD E3CC-FC79-3A74-EF6E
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

    /// Whether no update may start: the board runs on a low or critical
    /// battery, which the state is only without input.
    // uses-cert: stamp GOLD C2F1-3341-212D-5807
    [[nodiscard]] bool holdsUpdate() const noexcept
    {
        const BatteryState now = state_;
        return now == BatteryState::Low || now == BatteryState::Critical;
    }

private:
    std::atomic<BatteryState> state_{BatteryState::Unknown};
};

}  // namespace power
