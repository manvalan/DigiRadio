// uses-cert: stamp-file GOLD 0C5A-9EFE-1091-81AB
/// @file
/// Values of the local clock: calendar arithmetic and the time of Rome.
#pragma once

#include <cstdint>

namespace svc {

/// Seconds in one minute, one hour and one day.
constexpr std::int64_t kSecondsPerMinute = 60;
constexpr std::int64_t kSecondsPerHour = 3600;
constexpr std::int64_t kSecondsPerDay = 86400;

/// Days of a week.
constexpr std::int64_t kDaysPerWeek = 7;

/// Weekday of 1970-01-01, a Thursday; 0 is Monday.
constexpr std::int64_t kEpochWeekday = 3;

/// Offset of Rome from UTC, in seconds: winter and summer time.
constexpr std::int64_t kRomeWinterOffsetSeconds = 3600;
constexpr std::int64_t kRomeSummerOffsetSeconds = 7200;

/// EU rule: summer time runs from the last Sunday of March to the last
/// Sunday of October, changing at this UTC hour.
constexpr std::int64_t kDstChangeUtcHour = 1;
constexpr unsigned kDstStartMonth = 3;
constexpr unsigned kDstEndMonth = 10;

/// Days of March and of October: the last day of a change month.
constexpr unsigned kDaysInDstMonth = 31;

/// The values below are those of the civil calendar algorithms of Howard
/// Hinnant, whose year starts on 1 March and whose era is 400 years.
constexpr std::int64_t kYearsPerEra = 400;
constexpr std::int64_t kDaysPerEra = 146097;

/// Days from 0000-03-01 to 1970-01-01.
constexpr std::int64_t kEpochShiftDays = 719468;

/// Days of a common year.
constexpr std::int64_t kDaysPerYear = 365;

/// Years between leap days, and between the skipped ones.
constexpr std::int64_t kLeapCycleYears = 4;
constexpr std::int64_t kCenturyYears = 100;

/// Last day of the first 4 years, days of the first century, and last day
/// of the era, counted from the start of the era.
constexpr std::int64_t kLastDayOfLeapCycle = 1460;
constexpr std::int64_t kDaysPerCentury = 36524;
constexpr std::int64_t kLastDayOfEra = 146096;

/// Month lengths from March repeat as 153 days every 5 months.
constexpr unsigned kDaysPerFiveMonths = 153;
constexpr unsigned kFiveMonths = 5;

/// March is month 3; January and February end the previous year.
constexpr unsigned kMarch = 3;
constexpr unsigned kMonthsBeforeMarch = 9;

}  // namespace svc
