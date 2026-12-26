// uses-cert: stamp-file GOLD 4B48-C0EB-730A-3BF0
/// @file
/// Limits of the alarms and of the wake-up fade-in.
#pragma once

#include <cstddef>
#include <cstdint>
#include <limits>

#include "core/quantity.hpp"
#include "core/units.hpp"
#include "core/unit_ranges.hpp"
#include "svc/minute_unit.hpp"
#include "svc/tune_target_constants.hpp"

namespace svc {

/// Most alarms the radio keeps.
inline constexpr std::size_t kMaxAlarms = 8;

/// First identity of an alarm, and the largest number one can be.
inline constexpr std::uint32_t kFirstAlarmId = 1;
inline constexpr std::uint32_t kLastAlarmId =
    std::numeric_limits<std::uint32_t>::max();

/// Weekday mask of every day: bit 0 is Monday, bit 6 is Sunday.
inline constexpr int kAllWeekdaysMask = 0x7F;

/// Longest and default wake-up fade-in.
inline constexpr core::Delay<core::s> kMaxAlarmFadeIn{300};
inline constexpr core::Delay<core::s> kDefaultAlarmFadeIn{30};

/// Longest time an alarm keeps the radio on; 0 keeps it on.
inline constexpr core::Delay<minute> kMaxAlarmDuration{720};

/// Volume the wake-up fade-in starts from.
inline constexpr core::VolumeLevel kAlarmRampStart =
    core::VolumeLevel::fixed(core::Level<core::ddB>{-450});

/// Longest forward jump of the local time whose alarms still fire: the hour
/// of summer time and one minute.
inline constexpr core::Delay<core::s> kAlarmMaxLocalGap{3660};

/// Text the caller sends to confirm the reset of unreadable alarms.
inline constexpr char kAlarmsResetConfirmation[] = "reset-alarms";

/// Days of a week, and the length of an hour, a day and a week.
inline constexpr int kDaysPerWeek = 7;
inline constexpr core::Delay<minute> kOneHour{60};
inline constexpr core::Delay<minute> kOneDay{1440};
inline constexpr core::Delay<minute> kOneWeek{kOneDay * kDaysPerWeek};

/// Version written as the first byte of the stored alarms: every record
/// starts with the identity of the alarm and the header holds the next one.
inline constexpr std::uint8_t kAlarmBlobVersion = 3;

/// The versions before it, without identities. The second has the volume in
/// tenths of a decibel, the first in whole decibels in one byte. Both are
/// read and never written.
inline constexpr std::uint8_t kAlarmSecondBlobVersion = 2;
inline constexpr std::uint8_t kAlarmFirstBlobVersion = 1;

/// Header of the stored alarms: version, number of records and, from the
/// third version, the next identity. The CRC-32 of all the bytes before it
/// closes the blob.
inline constexpr std::size_t kAlarmBlobVersionOffset = 0;
inline constexpr std::size_t kAlarmBlobCountOffset = 1;
inline constexpr std::size_t kAlarmBlobNextIdOffset = 2;
inline constexpr std::size_t kAlarmOldHeaderBytes = 2;
inline constexpr std::size_t kAlarmBlobHeaderBytes =
    kAlarmBlobNextIdOffset + kWordBytes;

/// Offsets inside one record. The station is a stored tuning target behind
/// a presence flag; the volume is two bytes (see stored_volume.hpp); the two
/// times are words.
inline constexpr std::size_t kAlarmActionOffset = 0;
inline constexpr std::size_t kAlarmStateOffset = 1;
inline constexpr std::size_t kAlarmHourOffset = 2;
inline constexpr std::size_t kAlarmMinuteOffset = 3;
inline constexpr std::size_t kAlarmDaysOffset = 4;
inline constexpr std::size_t kAlarmHasStationOffset = 5;
inline constexpr std::size_t kAlarmTargetOffset = 6;
inline constexpr std::size_t kAlarmVolumeOffset =
    kAlarmTargetOffset + kTuneTargetBytes;
inline constexpr std::size_t kAlarmDurationOffset = kAlarmVolumeOffset + 2;
inline constexpr std::size_t kAlarmFadeInOffset =
    kAlarmDurationOffset + kWordBytes;
inline constexpr std::size_t kAlarmRecordBytes =
    kAlarmFadeInOffset + kWordBytes;

/// Bytes of the identity and of a whole record of the written version.
inline constexpr std::size_t kAlarmIdBytes = kWordBytes;
inline constexpr std::size_t kAlarmEntryBytes =
    kAlarmIdBytes + kAlarmRecordBytes;

/// Bytes of a record of the first version: one volume byte less.
inline constexpr std::size_t kAlarmFirstRecordBytes = kAlarmRecordBytes - 1;

}  // namespace svc
