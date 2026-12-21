// uses-cert: stamp-file GOLD A0A1-58C7-BB12-ED14
/// @file
/// The local time, valid only after the clock was synchronized.
#pragma once

#include <cstdint>
#include <expected>

#include "svc/local_time.hpp"

namespace svc {

/// Whether the time of the device can be trusted.
enum class ClockState : std::uint8_t { NotSynced, Synced };

/// Why the clock gives no time.
enum class ClockError : std::uint8_t { NotSynced };

/// Gives the time of Rome once somebody has synchronized the device; the
/// instant comes from the caller.
// uses-cert: stamp GOLD 9F94-1CB8-0E0F-B6C7
class Clock {
public:
    /// Records that the time of the device is now right.
    void markSynced() noexcept;

    /// The local time at the instant, or NotSynced.
    [[nodiscard]] std::expected<LocalTime, ClockError> now(
        std::int64_t epochSeconds) const;

    /// Whether the clock was synchronized.
    [[nodiscard]] ClockState state() const noexcept;

private:
    ClockState state_{ClockState::NotSynced};
};

}  // namespace svc
