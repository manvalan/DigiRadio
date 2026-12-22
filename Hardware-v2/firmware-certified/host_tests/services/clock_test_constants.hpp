// uses-cert: stamp-file GOLD 29DE-0B57-CF73-7441
/// @file
/// Values used by the tests of the local clock.
#pragma once

#include <chrono>
#include <cstdint>

#include "svc/local_time.hpp"
#include "svc/utc_time.hpp"

namespace svc_test {

/// Days from 1970-01-01 to 2028-02-29.
constexpr std::int64_t kLeapDayDays = 21243;

/// The leap day, the epoch and the day before it.
constexpr std::chrono::year_month_day kLeapDate{
    std::chrono::year{2028}, std::chrono::February, std::chrono::day{29}};
constexpr std::chrono::year_month_day kEpochDate{
    std::chrono::year{1970}, std::chrono::January, std::chrono::day{1}};
constexpr std::chrono::year_month_day kDayBeforeTheEpoch{
    std::chrono::year{1969}, std::chrono::December, std::chrono::day{31}};

/// 1970-01-01 00:00:00 UTC.
constexpr svc::UtcTime kEpoch{core::Delay<core::s>{0}};

/// 2026-03-29 00:59:59 and 01:00:00 UTC: summer time starts.
constexpr svc::UtcTime kLastWinterSecond2026{core::Delay<core::s>{1774745999}};
constexpr svc::UtcTime kFirstSummerSecond2026{core::Delay<core::s>{1774746000}};

/// 2026-10-25 00:59:59 and 01:00:00 UTC: summer time ends.
constexpr svc::UtcTime kLastSummerSecond2026{core::Delay<core::s>{1792889999}};
constexpr svc::UtcTime kFirstWinterSecond2026{core::Delay<core::s>{1792890000}};

/// 2027-03-28 00:59:59 and 01:00:00 UTC: summer time starts.
constexpr svc::UtcTime kLastWinterSecond2027{core::Delay<core::s>{1806195599}};
constexpr svc::UtcTime kFirstSummerSecond2027{core::Delay<core::s>{1806195600}};

/// 2028-02-29 12:00:00 UTC, a Tuesday.
constexpr svc::UtcTime kLeapDayNoon{core::Delay<core::s>{1835438400}};

/// 2026-12-20 22:59:59 and 23:00:00 UTC: Sunday to Monday in Rome.
constexpr svc::UtcTime kLastSundaySecond{core::Delay<core::s>{1797807599}};
constexpr svc::UtcTime kFirstMondaySecond{core::Delay<core::s>{1797807600}};

/// 2026-07-14 22:00:00 UTC: Wednesday midnight in Rome, summer.
constexpr svc::UtcTime kSummerMidnight{core::Delay<core::s>{1784066400}};

/// Weekdays.
constexpr svc::Weekday kMonday = svc::Weekday::Monday;
constexpr svc::Weekday kTuesday = svc::Weekday::Tuesday;
constexpr svc::Weekday kWednesday = svc::Weekday::Wednesday;
constexpr svc::Weekday kThursday = svc::Weekday::Thursday;
constexpr svc::Weekday kSunday = svc::Weekday::Sunday;

/// Hours and the last minute of an hour, for the expected local times.
constexpr int kThreeOClock = 3;
constexpr int kThirteen = 13;
constexpr int kLastHour = 23;
constexpr int kLastMinute = 59;

}  // namespace svc_test
