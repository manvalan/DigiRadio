// uses-cert: stamp-file GOLD E89E-DD59-F1EF-78F3
/// @file
/// Local minutes used by the tests of the trigger.
#pragma once

#include <cstdint>

namespace alarm_test {

/// Sunday 2027-03-28, when the clock jumps from 02:00 to 03:00: 01:59,
/// 02:10, 02:30, 02:40 and 03:00.
inline constexpr std::int64_t kMarchBefore = 30103319;
inline constexpr std::int64_t kMarchTen = 30103330;
inline constexpr std::int64_t kMarchHalf = 30103350;
inline constexpr std::int64_t kMarchForty = 30103360;
inline constexpr std::int64_t kMarchAfter = 30103380;

/// Sunday 2027-10-31, when 02:00 to 02:59 are lived twice: 02:00, 02:30
/// and 02:59.
inline constexpr std::int64_t kOctoberTwo = 30415800;
inline constexpr std::int64_t kOctoberHalf = 30415830;
inline constexpr std::int64_t kOctoberLast = 30415859;

/// The longest jump that is caught up and one minute more, in minutes.
inline constexpr std::int64_t kLongestGap = 61;

/// Hours and minutes of the alarms of the tests.
inline constexpr int kTwo = 2;
inline constexpr int kTen = 10;
inline constexpr int kThirty = 30;
inline constexpr int kForty = 40;
inline constexpr int kFive = 5;

/// Monday to Friday.
inline constexpr int kWorkDays = 0x1F;

}  // namespace alarm_test
