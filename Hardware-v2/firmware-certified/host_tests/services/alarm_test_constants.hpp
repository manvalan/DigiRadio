// uses-cert: stamp-file GOLD CD24-940F-444A-771C
/// @file
/// Values used by the tests of the alarms.
#pragma once

#include "core/quantity.hpp"
#include <array>
#include <cstddef>
#include <cstdint>

#include "svc/alarm_types.hpp"
#include "svc/local_time.hpp"
#include "svc/minute_unit.hpp"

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

inline constexpr core::Level<core::ddB> kLowestVolume{-800};
inline constexpr core::Level<core::ddB> kVolumeBelowRange{-801};
inline constexpr core::Level<core::ddB> kLoudestVolume{120};
inline constexpr core::Level<core::ddB> kVolumeAboveRange{121};
inline constexpr core::Level<core::ddB> kTenthsVolume{-125};
inline constexpr core::Delay<svc::minute> kNoDuration{0};
inline constexpr core::Delay<svc::minute> kNegativeDuration{-1};
inline constexpr core::Delay<svc::minute> kOneMinute{1};
inline constexpr core::Delay<svc::minute> kLongestMinutes{720};
inline constexpr core::Delay<svc::minute> kMinutesAboveRange{721};
inline constexpr core::Delay<core::s> kNoFade{0};
inline constexpr core::Delay<core::s> kNegativeFade{-1};
inline constexpr core::Delay<core::s> kTwoSeconds{2};
inline constexpr core::Delay<core::s> kLongestFadeSeconds{300};
inline constexpr core::Delay<core::s> kFadeAboveRangeSeconds{301};

inline constexpr svc::Weekday kSaturday = svc::Weekday::Saturday;
inline constexpr svc::Weekday kSunday = svc::Weekday::Sunday;
inline constexpr int kMondayAndSunday = 0x41;
inline constexpr core::Delay<svc::minute> kDayMinutes{1440};
inline constexpr core::Delay<svc::minute> kWeekMinutes{10080};
/// From Sunday 23:59 to Monday kHour:kMinute.
inline constexpr core::Delay<svc::minute> kMinutesFromSundayEnd{451};

inline constexpr std::size_t kCapacity = 8;

/// Identities of the alarms: the one after the first three, one that a
/// table of eight never gave and the last there is.
inline constexpr std::uint32_t kThirdId = 3;
inline constexpr std::uint32_t kFourthId = 4;
/// One identity more than the table holds.
inline constexpr std::array<std::uint32_t, 9> kNineIds{1, 2, 3, 4, 5,
                                                       6, 7, 8, 9};
inline constexpr std::uint32_t kUnknownId = 9;
inline constexpr std::uint32_t kLastId = 0xFFFFFFFF;

inline constexpr int kSundayOnly = 0x40;
/// From 01:01 to 02:00.
inline constexpr core::Delay<svc::minute> kMinutesToNextHour{59};

inline constexpr std::uint32_t kServiceId = 0x5201;
/// Header with the next identity, two records of 35 bytes and the CRC-32.
inline constexpr std::size_t kTwoAlarmBytes = 80;
inline constexpr std::size_t kChecksumBytes = 4;

/// The header of the written version and one record: identity and alarm.
inline constexpr std::size_t kHeaderBytes = 6;
inline constexpr std::size_t kRecordBytes = 35;

/// Offsets in the blob of the next identity and of the identities of the
/// first two records: their lowest byte.
inline constexpr std::size_t kNextIdAt = 2;
inline constexpr std::size_t kFirstIdAt = 6;
inline constexpr std::size_t kSecondIdAt = 41;

/// Offsets in the blob of fields of the first record.
inline constexpr std::size_t kActionAt = 10;
inline constexpr std::size_t kStateAt = 11;
inline constexpr std::size_t kHasStationAt = 15;
inline constexpr std::size_t kSidFlagAt = 21;

/// Offsets in the blob of fields of the second record, a DAB alarm.
inline constexpr std::size_t kSecondHourAt = 47;
inline constexpr std::size_t kSecondDaysAt = 49;
inline constexpr std::size_t kSecondBandAt = 51;
inline constexpr std::size_t kSecondDabIndexAt = 52;

/// The versions of the stored alarms: the one written, the two old ones and
/// one that does not exist.
inline constexpr std::uint8_t kWrittenVersion = 3;
inline constexpr std::uint8_t kSecondVersion = 2;
inline constexpr std::uint8_t kOldVersion = 1;
inline constexpr std::uint8_t kFutureVersion = 4;

/// The volume of the first record of the blob, two bytes.
inline constexpr std::size_t kVolumeAt = 31;

/// A blob of version 1 as a radio wrote it: one alarm, FM 100300 kHz,
/// Monday 07:30, -20 dB, 60 minutes, fade-in 30 s.
inline constexpr std::array<std::uint8_t, 36> kFirstVersionBlob{
    0x01, 0x01, 0x00, 0x00, 0x07, 0x1E, 0x01, 0x01, 0x00, 0xCC, 0x87, 0x01,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xEC,
    0x3C, 0x00, 0x00, 0x00, 0x1E, 0x00, 0x00, 0x00, 0x91, 0x7C, 0xF4, 0x85};

/// Its duration and fade-in.
inline constexpr core::Delay<svc::minute> kFirstVersionDuration{60};
inline constexpr core::Delay<core::s> kFirstVersionFade{30};

/// The volume of kFirstVersionBlob.
inline constexpr core::Level<core::ddB> kFirstVersionVolume{-200};

/// A blob of version 2 as the release before this one wrote it: one alarm,
/// FM 100300 kHz, Monday 07:30, -12.5 dB, 60 minutes, fade-in 30 s.
inline constexpr std::array<std::uint8_t, 37> kSecondVersionBlob{
    0x02, 0x01, 0x00, 0x00, 0x07, 0x1E, 0x01, 0x01, 0x00, 0xCC, 0x87, 0x01,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x83,
    0xFF, 0x3C, 0x00, 0x00, 0x00, 0x1E, 0x00, 0x00, 0x00, 0x3B, 0x26, 0x4A,
    0x12};

/// A ramp from -45 dB to -15 dB in 30 s: 1 dB each second.
inline constexpr core::VolumeLevel kTargetDb =
    core::VolumeLevel::fixed(core::Level<core::ddB>{-150});
inline constexpr core::VolumeLevel kRampStartDb =
    core::VolumeLevel::fixed(core::Level<core::ddB>{-450});
inline constexpr svc::FadeIn kRamp =
    svc::FadeIn::fixed(core::Delay<core::s>{30});
inline constexpr core::Delay<core::ms> kRampMs{30000};
inline constexpr core::Delay<core::ms> kHalfRampMs{15000};
inline constexpr core::VolumeLevel kHalfRampDb =
    core::VolumeLevel::fixed(core::Level<core::ddB>{-300});
inline constexpr core::VolumeLevel kLastStepDb =
    core::VolumeLevel::fixed(core::Level<core::ddB>{-160});
inline constexpr core::Delay<core::ms> kRampStepMs{100};
inline constexpr core::Delay<core::ms> kLongestMs{0xFFFFFFFF};
inline constexpr core::VolumeLevel kBelowStartDb =
    core::VolumeLevel::fixed(core::Level<core::ddB>{-600});
/// The longest fade and its last millisecond.
inline constexpr svc::FadeIn kLongestRamp =
    svc::FadeIn::fixed(core::Delay<core::s>{300});
inline constexpr core::Delay<core::ms> kLongestRampLastMs{299999};
inline constexpr svc::FadeIn kNoRamp =
    svc::FadeIn::fixed(core::Delay<core::s>{0});
/// The loudest target and the level one step of the ramp below it.
inline constexpr core::VolumeLevel kLoudestTarget =
    core::VolumeLevel::fixed(core::Level<core::ddB>{120});
inline constexpr core::VolumeLevel kFullVolume =
    core::VolumeLevel::fixed(core::Level<core::ddB>{0});
inline constexpr core::VolumeLevel kOneBelowFull =
    core::VolumeLevel::fixed(core::Level<core::ddB>{-10});

}  // namespace alarm_test
