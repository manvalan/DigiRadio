// uses-cert: stamp-file GOLD 72EE-995D-76F3-8720
/// @file
/// Limits of the alarms and of the wake-up fade-in.
#pragma once

#include <cstddef>
#include <cstdint>

namespace svc {

/// Most alarms the radio keeps.
inline constexpr std::size_t kMaxAlarms = 8;

/// Latest hour and minute of an alarm; the earliest are 0.
inline constexpr int kMaxAlarmHour = 23;
inline constexpr int kMaxAlarmMinute = 59;

/// Weekday mask of every day: bit 0 is Monday, bit 6 is Sunday.
inline constexpr std::uint8_t kAllWeekdaysMask = 0x7F;

/// Longest and default wake-up fade-in, in seconds.
inline constexpr int kMaxAlarmFadeInSeconds = 300;
inline constexpr int kDefaultAlarmFadeInSeconds = 30;

/// Longest time an alarm keeps the radio on, in minutes; 0 keeps it on.
inline constexpr int kMaxAlarmDurationMinutes = 720;

/// Volume the wake-up fade-in starts from, in dB.
inline constexpr int kAlarmRampStartDb = -45;

/// Minutes of the clock units.
inline constexpr std::uint32_t kMinutesPerHour = 60;
inline constexpr std::uint32_t kMinutesPerDay = 1440;
inline constexpr std::uint32_t kDaysPerWeek = 7;
inline constexpr std::uint32_t kMinutesPerWeek = kDaysPerWeek * kMinutesPerDay;

}  // namespace svc
