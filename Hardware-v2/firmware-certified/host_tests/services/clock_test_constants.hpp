// uses-cert: stamp-file GOLD 365A-C538-A9E9-19D0
/// @file
/// Values used by the tests of the local clock.
#pragma once

#include <cstdint>

namespace svc_test {

/// Days from 1970-01-01 to 2028-02-29.
constexpr std::int64_t kLeapDayDays = 21243;

/// The date of the leap day.
constexpr int kLeapYear = 2028;
constexpr unsigned kLeapMonth = 2;
constexpr unsigned kLeapDay = 29;

/// The year of the epoch.
constexpr int kEpochYear = 1970;

/// The last day of a year.
constexpr unsigned kDecember = 12;
constexpr unsigned kLastOfDecember = 31;

/// 1970-01-01 00:00:00 UTC.
constexpr std::int64_t kEpoch = 0;

/// 2026-03-29 00:59:59 and 01:00:00 UTC: summer time starts.
constexpr std::int64_t kLastWinterSecond2026 = 1774745999;
constexpr std::int64_t kFirstSummerSecond2026 = 1774746000;

/// 2026-10-25 00:59:59 and 01:00:00 UTC: summer time ends.
constexpr std::int64_t kLastSummerSecond2026 = 1792889999;
constexpr std::int64_t kFirstWinterSecond2026 = 1792890000;

/// 2027-03-28 00:59:59 and 01:00:00 UTC: summer time starts.
constexpr std::int64_t kLastWinterSecond2027 = 1806195599;
constexpr std::int64_t kFirstSummerSecond2027 = 1806195600;

/// 2028-02-29 12:00:00 UTC, a Tuesday.
constexpr std::int64_t kLeapDayNoon = 1835438400;

/// 2026-12-20 22:59:59 and 23:00:00 UTC: Sunday to Monday in Rome.
constexpr std::int64_t kLastSundaySecond = 1797807599;
constexpr std::int64_t kFirstMondaySecond = 1797807600;

/// 2026-07-14 22:00:00 UTC: Wednesday midnight in Rome, summer.
constexpr std::int64_t kSummerMidnight = 1784066400;

/// Weekdays, 0 is Monday.
constexpr std::uint8_t kMonday = 0;
constexpr std::uint8_t kTuesday = 1;
constexpr std::uint8_t kWednesday = 2;
constexpr std::uint8_t kThursday = 3;
constexpr std::uint8_t kSunday = 6;

/// Hours and the last minute of an hour, for the expected local times.
constexpr std::uint8_t kThreeOClock = 3;
constexpr std::uint8_t kThirteen = 13;
constexpr std::uint8_t kLastHour = 23;
constexpr std::uint8_t kLastMinute = 59;

}  // namespace svc_test
