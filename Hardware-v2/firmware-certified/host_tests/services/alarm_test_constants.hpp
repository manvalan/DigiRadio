// uses-cert: stamp-file GOLD A9D5-1C3B-94C1-A4B0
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

}  // namespace alarm_test
