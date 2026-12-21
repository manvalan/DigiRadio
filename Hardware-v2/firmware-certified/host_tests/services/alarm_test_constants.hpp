// uses-cert: stamp-file GOLD F1B5-2155-5CF1-86D8
/// @file
/// Values used by the tests of the alarms.
#pragma once

#include <cstddef>
#include <cstdint>

namespace alarm_test {

inline constexpr int kBelowZero = -1;
inline constexpr int kLastHour = 23;
inline constexpr int kHourAboveRange = 24;
inline constexpr int kLastMinute = 59;
inline constexpr int kMinuteAboveRange = 60;
inline constexpr int kNoDay = 0;
inline constexpr int kMondayOnly = 1;
inline constexpr int kEveryDay = 0x7F;
inline constexpr int kDaysAboveRange = 0x80;

inline constexpr int kHour = 7;
inline constexpr int kMinute = 30;

inline constexpr std::uint32_t kFmKhz = 100300;
inline constexpr std::uint32_t kFmOffRasterKhz = 100325;
inline constexpr std::uint8_t kDabIndex = 12;
inline constexpr std::uint8_t kDabIndexAboveRange = 38;

inline constexpr int kLowestVolumeDb = -80;
inline constexpr int kVolumeBelowRangeDb = -81;
inline constexpr int kLongestMinutes = 720;
inline constexpr int kMinutesAboveRange = 721;
inline constexpr int kLongestFadeSeconds = 300;
inline constexpr int kFadeAboveRangeSeconds = 301;

}  // namespace alarm_test
