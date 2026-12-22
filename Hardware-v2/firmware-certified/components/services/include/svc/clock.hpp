// uses-cert: stamp-file GOLD 161A-DE7A-CB85-CA2D
/// @file
/// The local time, valid only after the clock was synchronized.
#pragma once

#include <cstdint>
#include <expected>

#include "svc/local_time.hpp"
#include "svc/utc_time.hpp"

namespace svc {

/// Whether the time of the device can be trusted.
enum class ClockState : std::uint8_t { NotSynced, Synced };

/// Why the clock gives no time.
enum class ClockError : std::uint8_t { NotSynced };

/// Gives the time of Rome once somebody has synchronized the device; the
/// instant comes from the caller.
// uses-cert: stamp GOLD 32DE-3062-40A0-C1BF
class Clock {
public:
    /// Records that the time of the device is now right.
    void markSynced() noexcept;

    /// The local time at the instant, or NotSynced.
    [[nodiscard]] std::expected<LocalTime, ClockError> now(
        UtcTime utc) const;

    /// Whether the clock was synchronized.
    [[nodiscard]] ClockState state() const noexcept;

private:
    ClockState state_{ClockState::NotSynced};
};

}  // namespace svc
