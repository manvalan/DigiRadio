// uses-cert: stamp-file GOLD 5353-22FC-6003-B891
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

}  // namespace svc_test
