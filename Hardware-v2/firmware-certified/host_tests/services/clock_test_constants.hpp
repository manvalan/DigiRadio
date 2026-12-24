// uses-cert: stamp-file GOLD 2DB1-ED3C-0D75-3FDF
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

/// Wednesday 2026-12-23 12:00:00 UTC, 13:00 in Rome.
constexpr std::int64_t kWednesdayNoonUtc = 1798027200;

/// When the sample of the tests is taken, in milliseconds from the boot.
constexpr std::int64_t kTakenAtMs = 10000;

/// One minute after the sample; just before and at one second after it.
constexpr std::int64_t kOneMinuteLaterMs = 70000;
constexpr std::int64_t kJustBeforeOneSecondMs = 10999;
constexpr std::int64_t kOneSecondLaterMs = 11000;

/// Just before the sample was taken.
constexpr std::int64_t kBeforeTheSampleMs = 9999;

/// Further than a 32-bit millisecond counter reaches, and its seconds.
constexpr std::int64_t kPastTheWrapMs = 4294977296;
constexpr std::int64_t kPastTheWrapSeconds = 4294967;

/// Rounds of the concurrency tests.
constexpr int kConcurrentRounds = 2000;

/// 2025-12-31 23:59:59 and 2026-01-01 00:00:00 UTC.
constexpr std::int64_t kLastImplausibleUtc = 1767225599;
constexpr std::int64_t kFirstPlausibleUtc = 1767225600;

/// 2099-12-31 23:59:59 UTC and the second after it.
constexpr std::int64_t kLastPlausibleUtc = 4102444799;
constexpr std::int64_t kFirstTooLateUtc = 4102444800;

/// Instants at which a later sample is taken.
constexpr std::int64_t kEarlierMs = 5000;
constexpr std::int64_t kLaterMs = 20000;
constexpr std::int64_t kOneHourLaterMs = 3610000;

/// Six hours after the sample, and the millisecond before.
constexpr std::int64_t kJustBeforeExpiryMs = 21609999;
constexpr std::int64_t kExpiryMs = 21610000;

/// Six hours in seconds, and the second before.
constexpr std::int64_t kExpirySeconds = 21600;
constexpr std::int64_t kJustBeforeExpirySeconds = 21599;

}  // namespace svc_test
