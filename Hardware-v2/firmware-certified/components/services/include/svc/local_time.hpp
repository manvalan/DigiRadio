// uses-cert: stamp-file GOLD C86A-2D08-684C-0970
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
// uses-cert: stamp GOLD 319E-D56B-2482-75A2
struct HourRange {
    /// The first hour.
    static constexpr int kMin = 0;
    /// The last hour.
    static constexpr int kMax = kLastHourOfDay;
};

/// Minutes an hour can have.
// uses-cert: stamp GOLD 25D3-710E-5116-398F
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
// uses-cert: stamp GOLD AA89-3D91-08B8-5ED3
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
