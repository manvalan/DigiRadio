// uses-cert: stamp-file GOLD B69F-A66F-0D35-3FA3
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

}  // namespace svc_test
