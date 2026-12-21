// uses-cert: stamp-file GOLD 4FA8-A7F9-498B-0C4D
/// @file
/// Limits of the alarms and of the wake-up fade-in.
#pragma once

#include <cstddef>
#include <cstdint>

#include "svc/tune_target_constants.hpp"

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

/// NVS key of the stored alarms.
inline constexpr char kAlarmsKey[] = "alarms";

/// Version written as the first byte of the stored alarms.
inline constexpr std::uint8_t kAlarmBlobVersion = 1;

/// Header of the stored alarms: version and number of records. The CRC-32
/// of all the bytes before it closes the blob.
inline constexpr std::size_t kAlarmBlobVersionOffset = 0;
inline constexpr std::size_t kAlarmBlobCountOffset = 1;
inline constexpr std::size_t kAlarmBlobHeaderBytes = 2;

/// Offsets inside one record. The station is a stored tuning target behind
/// a presence flag; the volume is a signed byte; the two times are words.
inline constexpr std::size_t kAlarmActionOffset = 0;
inline constexpr std::size_t kAlarmStateOffset = 1;
inline constexpr std::size_t kAlarmHourOffset = 2;
inline constexpr std::size_t kAlarmMinuteOffset = 3;
inline constexpr std::size_t kAlarmDaysOffset = 4;
inline constexpr std::size_t kAlarmHasStationOffset = 5;
inline constexpr std::size_t kAlarmTargetOffset = 6;
inline constexpr std::size_t kAlarmVolumeOffset =
    kAlarmTargetOffset + kTuneTargetBytes;
inline constexpr std::size_t kAlarmDurationOffset = kAlarmVolumeOffset + 1;
inline constexpr std::size_t kAlarmFadeInOffset =
    kAlarmDurationOffset + kWordBytes;
inline constexpr std::size_t kAlarmRecordBytes =
    kAlarmFadeInOffset + kWordBytes;

}  // namespace svc
