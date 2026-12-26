// uses-cert: stamp-file GOLD 6B6F-3B4C-FA5C-4EF6
/// @file
/// Values used by the tests of the local minutes and of the journal.
#pragma once

#include <chrono>
#include <cstddef>
#include <cstdint>

namespace alarm_test {

/// Monday 2027-01-04 as a day from 1970-01-01, and 07:00 of it as a minute.
inline constexpr std::chrono::days kMondayDay{20822};
inline constexpr std::int64_t kMondaySeven = 29984100;
/// Minutes of an ordinary day.
inline constexpr int kMinutesOfDay = 1440;

inline constexpr int kSeven = 7;

/// An alarm that never fired, and the ninth one.
inline constexpr std::uint32_t kOtherAlarm = 5;
inline constexpr std::uint32_t kNinthAlarm = 9;

}  // namespace alarm_test
