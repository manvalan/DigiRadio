// uses-cert: stamp-file GOLD F5C7-0100-D537-CCFF
/// @file
/// The values of an alarm, each valid by construction.
#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>

#include "core/bounded.hpp"
#include "core/unit_ranges.hpp"
#include "svc/alarm_constants.hpp"
#include "svc/local_time.hpp"
#include "svc/playback_constants.hpp"

namespace svc {

/// Why an alarm was refused.
enum class AlarmError : std::uint8_t {
    BadHour,
    BadMinute,
    BadDays,
    MissingStation,
    BadStation,
    BadVolume,
    BadDuration,
    BadFadeIn
};

/// Sets of weekdays an alarm can have: at least one day.
// uses-cert: stamp GOLD 77E5-7741-7C44-CF31
struct WeekdayMaskRange {
    /// Monday only.
    static constexpr int kMin = 1;
    /// Every day.
    static constexpr int kMax = kAllWeekdaysMask;
};

/// Weekdays: bit 0 is Monday, bit 6 is Sunday.
using WeekdayMask = core::Bounded<int, WeekdayMaskRange>;

/// Times an alarm can keep the radio on.
// uses-cert: stamp GOLD 0E9B-5ED8-F4CD-9465
struct AlarmDurationRange {
    /// 0 keeps the radio on.
    static constexpr core::Delay<minute> kMin{0};
    /// The longest time.
    static constexpr core::Delay<minute> kMax = kMaxAlarmDuration;
};

/// Time until standby; 0 keeps the radio on.
using AlarmDuration =
    core::Bounded<core::Delay<minute>, AlarmDurationRange>;

/// Fades an alarm can have.
// uses-cert: stamp GOLD 78C4-36B3-A953-2F1E
struct FadeInRange {
    /// 0 starts at the volume.
    static constexpr core::Delay<core::s> kMin{0};
    /// The longest fade.
    static constexpr core::Delay<core::s> kMax = kMaxAlarmFadeIn;
};

/// Duration of the wake-up fade-in.
using FadeIn = core::Bounded<core::Delay<core::s>, FadeInRange>;

/// Positions a table of kMaxAlarms can have.
// uses-cert: stamp GOLD FF26-3A62-BE45-5D18
struct AlarmPositionRange {
    /// The first alarm.
    static constexpr std::size_t kMin = 0;
    /// The last alarm of a full table.
    static constexpr std::size_t kMax = kMaxAlarms - 1;
};

/// Position in the table of alarms, from 0.
using AlarmPosition = core::Bounded<std::size_t, AlarmPositionRange>;

/// When an alarm fires, in local time.
// uses-cert: stamp GOLD 2032-0CA4-F705-5588
struct AlarmTime {
    /// Hour of the day.
    HourOfDay hour{HourOfDay::fixed(0)};
    /// Minute of the hour.
    MinuteOfHour minute{MinuteOfHour::fixed(0)};
    /// The days it fires on.
    WeekdayMask days{WeekdayMask::fixed(kAllWeekdaysMask)};

    /// The time of the raw numbers, or the first one outside its range.
    [[nodiscard]] static std::expected<AlarmTime, AlarmError> make(
        int hour, int minute, int days) noexcept;
};

/// How an alarm sounds once it has turned the radio on.
// uses-cert: stamp GOLD 7B19-CFCE-A53F-C646
struct AlarmSound {
    /// Volume reached by the fade-in: any volume of the radio.
    core::VolumeLevel volume{kDefaultVolume};
    /// Time until standby.
    AlarmDuration duration{AlarmDuration::fixed(core::Delay<svc::minute>{0})};
    /// Duration of the fade-in.
    FadeIn fadeIn{FadeIn::fixed(kDefaultAlarmFadeIn)};

    /// The sound, or the first value outside its range.
    [[nodiscard]] static std::expected<AlarmSound, AlarmError> make(
        core::Level<core::ddB> volume, core::Delay<svc::minute> duration,
        core::Delay<core::s> fadeIn) noexcept;
};

}  // namespace svc
