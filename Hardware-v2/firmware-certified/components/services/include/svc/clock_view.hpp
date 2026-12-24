// uses-cert: stamp-file GOLD C367-00FC-4102-A3E2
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
// uses-cert: stamp GOLD B27E-6E11-8B87-45C2
struct ClockStatus {
    ClockState state;
    std::optional<TimeSource> source;
    std::optional<core::Delay<core::s>> age;

    /// Equal when all three are equal.
    [[nodiscard]] bool operator==(const ClockStatus&) const = default;
};

/// Reads the time at an instant of the monotonic clock, from any task.
// uses-cert: stamp GOLD C60F-D3DE-DF58-EC3F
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
