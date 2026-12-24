// uses-cert: stamp-file GOLD EE69-284E-1707-CA7A
/// @file
/// A moment of the week, already in local time.
#pragma once

#include <cstdint>

#include "core/bounded.hpp"
#include "svc/clock_constants.hpp"

namespace svc {

/// Day of the week; the week starts on Monday.
enum class Weekday : std::uint8_t {
    Monday,
    Tuesday,
    Wednesday,
    Thursday,
    Friday,
    Saturday,
    Sunday
};

/// Hours a day can have.
// uses-cert: stamp GOLD 7B02-4E5F-6F38-5397
struct HourRange {
    /// The first hour.
    static constexpr int kMin = 0;
    /// The last hour.
    static constexpr int kMax = kLastHourOfDay;
};

/// Minutes an hour can have.
// uses-cert: stamp GOLD CF99-C7E5-0C15-D3E4
struct MinuteRange {
    /// The first minute.
    static constexpr int kMin = 0;
    /// The last minute.
    static constexpr int kMax = kLastMinuteOfHour;
};

/// Hour of the day.
using HourOfDay = core::Bounded<int, HourRange>;

/// Minute of the hour.
using MinuteOfHour = core::Bounded<int, MinuteRange>;

/// Day of the week, hour and minute of the local clock.
// uses-cert: stamp GOLD D330-8C63-56BF-7677
struct LocalTime {
    /// Day of the week.
    Weekday weekday;
    /// Hour of the day.
    HourOfDay hour;
    /// Minute of the hour.
    MinuteOfHour minute;

    /// Equal when all three are equal.
    [[nodiscard]] bool operator==(const LocalTime&) const = default;
};

}  // namespace svc
