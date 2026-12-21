// uses-cert: stamp-file GOLD 8B58-567F-9535-6D31
/// @file
/// Values used by the tests of the alarms.
#pragma once

#include "core/quantity.hpp"
#include <cstddef>
#include <cstdint>

#include "svc/local_time.hpp"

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

inline constexpr core::Frequency<core::kHz> kFmKhz{100300};
inline constexpr core::Frequency<core::kHz> kFmOffRasterKhz{100325};
inline constexpr std::uint8_t kDabIndex = 12;
inline constexpr std::uint8_t kDabIndexAboveRange = 38;

inline constexpr int kLowestVolumeDb = -80;
inline constexpr int kVolumeBelowRangeDb = -81;
inline constexpr int kLongestMinutes = 720;
inline constexpr int kMinutesAboveRange = 721;
inline constexpr int kLongestFadeSeconds = 300;
inline constexpr int kFadeAboveRangeSeconds = 301;

inline constexpr svc::Weekday kSaturday = svc::Weekday::Saturday;
inline constexpr svc::Weekday kSunday = svc::Weekday::Sunday;
inline constexpr int kMondayAndSunday = 0x41;
inline constexpr std::uint32_t kDayMinutes = 1440;
inline constexpr std::uint32_t kWeekMinutes = 10080;
/// From Sunday 23:59 to Monday kHour:kMinute.
inline constexpr std::uint32_t kMinutesFromSundayEnd = 451;

inline constexpr std::size_t kCapacity = 8;

inline constexpr int kSundayOnly = 0x40;
/// From 01:01 to 02:00.
inline constexpr std::uint32_t kMinutesToNextHour = 59;

inline constexpr std::uint32_t kServiceId = 0x5201;
/// Header, two records of 30 bytes and the CRC-32.
inline constexpr std::size_t kTwoAlarmBytes = 66;
inline constexpr std::size_t kChecksumBytes = 4;

inline constexpr std::size_t kRecordBytes = 30;

/// Offsets in the blob of fields of the first record.
inline constexpr std::size_t kActionAt = 2;
inline constexpr std::size_t kStateAt = 3;
inline constexpr std::size_t kHasStationAt = 7;
inline constexpr std::size_t kSidFlagAt = 13;

/// Offsets in the blob of fields of the second record, a DAB alarm.
inline constexpr std::size_t kSecondHourAt = 34;
inline constexpr std::size_t kSecondDaysAt = 36;
inline constexpr std::size_t kSecondBandAt = 38;
inline constexpr std::size_t kSecondDabIndexAt = 39;

/// A ramp from -45 dB to -15 dB in 30 s: 1 dB each second.
inline constexpr int kTargetDb = -15;
inline constexpr int kRampStartDb = -45;
inline constexpr std::uint32_t kRampMs = 30000;
inline constexpr std::uint32_t kHalfRampMs = 15000;
inline constexpr int kHalfRampDb = -30;
inline constexpr int kLastStepDb = -16;
inline constexpr std::uint32_t kRampStepMs = 100;
inline constexpr std::uint32_t kLongestMs = 0xFFFFFFFF;
inline constexpr int kBelowStartDb = -60;

}  // namespace alarm_test
