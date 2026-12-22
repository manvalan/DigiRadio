// uses-cert: stamp-file GOLD 3A57-E195-E203-9993
/// @file
/// Port through which the time of the device is read.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>

#include "core/point.hpp"
#include "core/units.hpp"
#include "svc/local_time.hpp"
#include "svc/time_sample.hpp"

namespace svc {

/// Whether the time of the device can be trusted. In holdover the sources
/// have been silent for long: the time is still given.
enum class ClockState : std::uint8_t { NotSynced, Synced, Holdover };

/// Why the clock gives no time.
enum class ClockError : std::uint8_t { NotSynced };

/// The clock at one instant; source and age are present once synchronized.
// uses-cert: stamp GOLD 81B8-8AE0-AAC4-DA5B
struct ClockStatus {
    ClockState state;
    std::optional<TimeSource> source;
    std::optional<core::Delay<core::s>> age;

    /// Equal when all three are equal.
    [[nodiscard]] bool operator==(const ClockStatus&) const = default;
};

/// Reads the time at an instant of the monotonic clock, from any task.
// uses-cert: stamp GOLD 0FEC-6759-9148-D88D
class IClockView {
public:
    /// Lets the concrete view release its resources.
    virtual ~IClockView() = default;

    /// The time of Rome at the instant, or NotSynced.
    [[nodiscard]] virtual std::expected<LocalTime, ClockError> now(
        core::Instant<core::ms> at) const = 0;

    /// The UTC time at the instant, or NotSynced.
    [[nodiscard]] virtual std::expected<UtcTime, ClockError> utc(
        core::Instant<core::ms> at) const = 0;

    /// State, source and age of the time at the instant.
    [[nodiscard]] virtual ClockStatus status(
        core::Instant<core::ms> at) const = 0;
};

}  // namespace svc
