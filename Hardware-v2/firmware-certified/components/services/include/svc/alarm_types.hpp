// uses-cert: stamp-file GOLD A36F-B325-FABE-B372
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
// uses-cert: stamp GOLD F882-A6BC-2F26-204C
struct WeekdayMaskRange {
    /// Monday only.
    static constexpr int kMin = 1;
    /// Every day.
    static constexpr int kMax = kAllWeekdaysMask;
};

/// Weekdays: bit 0 is Monday, bit 6 is Sunday.
using WeekdayMask = core::Bounded<int, WeekdayMaskRange>;

/// Times an alarm can keep the radio on.
// uses-cert: stamp GOLD C985-6905-D171-ED48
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
// uses-cert: stamp GOLD 2166-0E87-DE9D-5587
struct FadeInRange {
    /// 0 starts at the volume.
    static constexpr core::Delay<core::s> kMin{0};
    /// The longest fade.
    static constexpr core::Delay<core::s> kMax = kMaxAlarmFadeIn;
};

/// Duration of the wake-up fade-in.
using FadeIn = core::Bounded<core::Delay<core::s>, FadeInRange>;

/// Numbers an alarm can be identified by.
// uses-cert: stamp GOLD 6DDD-F32C-449B-3140
struct AlarmIdRange {
    /// The first identity given.
    static constexpr std::uint32_t kMin = kFirstAlarmId;
    /// The largest number.
    static constexpr std::uint32_t kMax = kLastAlarmId;
};

/// Stable identity of an alarm; it takes no arithmetic.
using AlarmId = core::Bounded<std::uint32_t, AlarmIdRange>;

/// When an alarm fires, in local time.
// uses-cert: stamp GOLD A527-AC7E-1ACE-39EF
struct AlarmTime {
    /// Hour of the day.
    HourOfDay hour{HourOfDay::fixed(0)};
    /// Minute of the hour.
    MinuteOfHour minute{MinuteOfHour::fixed(0)};
    /// The days it fires on.
    WeekdayMask days{WeekdayMask::fixed(kAllWeekdaysMask)};

    /// Equal when the hour, the minute and the days are equal.
    [[nodiscard]] bool operator==(const AlarmTime&) const = default;

    /// The time of the raw numbers, or the first one outside its range.
    [[nodiscard]] static std::expected<AlarmTime, AlarmError> make(
        int hour, int minute, int days) noexcept;
};

/// How an alarm sounds once it has turned the radio on.
// uses-cert: stamp GOLD DDD9-780D-79F3-211D
struct AlarmSound {
    /// Volume reached by the fade-in: any volume of the radio.
    core::VolumeLevel volume{kDefaultVolume};
    /// Time until standby.
    AlarmDuration duration{AlarmDuration::fixed(core::Delay<svc::minute>{0})};
    /// Duration of the fade-in.
    FadeIn fadeIn{FadeIn::fixed(kDefaultAlarmFadeIn)};

    /// Equal when the volume, the duration and the fade-in are equal.
    [[nodiscard]] bool operator==(const AlarmSound&) const = default;

    /// The sound, or the first value outside its range.
    [[nodiscard]] static std::expected<AlarmSound, AlarmError> make(
        core::Level<core::ddB> volume, core::Delay<svc::minute> duration,
        core::Delay<core::s> fadeIn) noexcept;
};

}  // namespace svc
