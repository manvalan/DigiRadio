// uses-cert: stamp-file GOLD 6834-C55C-3F6D-DDB3
/// @file
/// Values used by the tests of the alarms.
#pragma once

#include "core/quantity.hpp"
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

inline constexpr core::Level<core::dB> kLowestVolumeDb{-80};
inline constexpr core::Level<core::dB> kVolumeBelowRangeDb{-81};
inline constexpr core::Level<core::dB> kLoudestVolumeDb{0};
inline constexpr core::Level<core::dB> kAboveZeroVolumeDb{1};
inline constexpr core::Level<core::ddB> kFractionalVolume{-125};
inline constexpr core::Level<core::ddB> kAboveZeroVolume{10};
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

inline constexpr int kSundayOnly = 0x40;
/// From 01:01 to 02:00.
inline constexpr core::Delay<svc::minute> kMinutesToNextHour{59};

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
inline constexpr core::VolumeLevel kFullVolume =
    core::VolumeLevel::fixed(core::Level<core::ddB>{0});
inline constexpr core::VolumeLevel kOneBelowFull =
    core::VolumeLevel::fixed(core::Level<core::ddB>{-10});

}  // namespace alarm_test
