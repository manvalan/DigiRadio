// uses-cert: stamp-file GOLD C624-E72C-1204-63A5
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

/// The last state read, written by the task that polls the chips and read by
/// whoever asks to power the analog domain on.
// uses-cert: stamp GOLD 5EDD-D0F6-E54B-246A
class BatteryLatch {
public:
    /// Records the state of the latest round. A round that could not read
    /// lifts no hold: a low or critical state stays until a valid reading.
    /// Only the polling task writes.
    // uses-cert: stamp GOLD 621E-89EB-8127-4F98
    void note(BatteryState state) noexcept
    {
        if (state != BatteryState::Unknown || !holdsUpdate()) {
            state_ = state;
        }
    }

    /// Whether the analog domain may not be powered on.
    // uses-cert: stamp GOLD 2315-100F-0014-EB42
    [[nodiscard]] bool holdsAnalog() const noexcept
    {
        return state_ == BatteryState::Critical;
    }

    /// Whether no update may start: the board runs on a low or critical
    /// battery, which the state is only without input.
    // uses-cert: stamp GOLD C58B-E863-685D-88A0
    [[nodiscard]] bool holdsUpdate() const noexcept
    {
        const BatteryState now = state_;
        return now == BatteryState::Low || now == BatteryState::Critical;
    }

    /// Whether the last valid reading was Normal: an input present, or a
    /// battery neither low nor critical. Unknown is not Normal.
    // uses-cert: stamp GOLD 3C06-5F48-D152-0791
    [[nodiscard]] bool readsNormal() const noexcept
    {
        return state_ == BatteryState::Normal;
    }

private:
    std::atomic<BatteryState> state_{BatteryState::Unknown};
};

}  // namespace power
