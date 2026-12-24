// uses-cert: stamp-file GOLD AA29-E106-2082-5E92
/// @file
/// A minute of the local calendar, as the alarm table shows it.
#pragma once

#include <chrono>
#include <string>

#include "svc/local_time.hpp"
#include "svc/utc_time.hpp"

namespace api {

/// Date, hour and minute in Rome.
// uses-cert: stamp GOLD C57C-556D-B00B-13A0
struct LocalMinute {
    /// Day of the calendar.
    std::chrono::year_month_day date;
    /// Hour of the day.
    svc::HourOfDay hour;
    /// Minute of the hour.
    svc::MinuteOfHour minute;
};

/// The minute it is in Rome at the instant.
[[nodiscard]] LocalMinute romeMinuteOf(svc::UtcTime utc);

/// "YYYY-MM-DDTHH:MM", the only place that writes it.
[[nodiscard]] std::string writeLocalMinute(const LocalMinute& local);

}  // namespace api
