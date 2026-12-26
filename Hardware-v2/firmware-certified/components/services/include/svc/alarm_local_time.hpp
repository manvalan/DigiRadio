// uses-cert: stamp-file GOLD 95E9-E052-0E7E-AB4E
/// @file
/// Date and time of the local calendar, and the minute an alarm counts in.
#pragma once

#include <chrono>

#include "core/point.hpp"
#include "svc/local_time.hpp"
#include "svc/minute_unit.hpp"

namespace svc {

/// A day of the local calendar, counted from 1970-01-01.
using LocalDay = std::chrono::local_days;

/// A day, hour and minute of the local clock. The weekday is that of the
/// day.
// uses-cert: stamp GOLD 5E46-E175-6589-BFED
class LocalStamp {
public:
    /// The stamp of that day at that hour and minute.
    [[nodiscard]] static LocalStamp of(LocalDay day, HourOfDay hour,
                                       MinuteOfHour minuteOfHour) noexcept;

    /// The day of the calendar.
    [[nodiscard]] LocalDay day() const noexcept;

    /// Weekday, hour and minute.
    [[nodiscard]] LocalTime time() const noexcept;

    /// Equal when the day and the time are equal.
    [[nodiscard]] bool operator==(const LocalStamp&) const = default;

private:
    LocalStamp(LocalDay day, LocalTime time) noexcept;

    LocalDay day_;
    LocalTime time_;
};

/// Origin of the local minutes: 1970-01-01 00:00 of the local calendar.
// uses-cert: stamp GOLD E90A-97D8-18CD-3DE9
struct LocalOrigin {};

/// A minute of the local calendar. A jump of the clock is a jump here: the
/// minutes of an hour lived twice have the same value both times.
using LocalMinute = core::Point<minute, LocalOrigin>;

/// The minute of the stamp.
[[nodiscard]] LocalMinute localMinuteOf(const LocalStamp& stamp) noexcept;

/// The stamp of a minute from 1970-01-01 on.
[[nodiscard]] LocalStamp localStampOf(LocalMinute at) noexcept;

}  // namespace svc
