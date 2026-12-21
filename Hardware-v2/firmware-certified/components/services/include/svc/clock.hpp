// uses-cert: stamp-file GOLD 4C23-DB5F-8006-BF81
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
// uses-cert: stamp GOLD 5A4E-80FF-3941-FE9B
class Clock {
public:
    /// The local time at the instant, or NotSynced.
    [[nodiscard]] std::expected<LocalTime, ClockError> now(
        std::int64_t epochSeconds) const;

    /// Whether the clock was synchronized.
    [[nodiscard]] ClockState state() const noexcept;

private:
    ClockState state_{ClockState::NotSynced};
};

}  // namespace svc
