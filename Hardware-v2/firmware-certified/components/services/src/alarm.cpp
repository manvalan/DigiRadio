// uses-cert: stamp-file GOLD 3FD3-5818-AE85-1898
/// @file
/// Checks of an alarm.

#include "svc/alarm.hpp"

#include <algorithm>
#include <cstdint>
#include <expected>
#include <optional>

namespace svc {

namespace {

/// Checks that TurnOn has a station and that the station can be tuned.
// uses-cert: stamp GOLD 59A4-7396-D73D-C2EF
std::expected<void, AlarmError> checkStation(const AlarmSpec& spec)
{
    if (!spec.station) {
        if (spec.action == AlarmAction::TurnOn) {
            return std::unexpected(AlarmError::MissingStation);
        }
        return {};
    }
    if (!checkTuneTarget(*spec.station)) {
        return std::unexpected(AlarmError::BadStation);
    }
    return {};
}

/// Checks that the volume is one the radio can play: whole dB, at most
/// the loudest a playback state holds.
// uses-cert: stamp GOLD 8C3B-E126-18B3-8766
std::expected<void, AlarmError> checkVolume(core::VolumeLevel level) noexcept
{
    const core::Level<core::ddB> exact = level.value();
    const auto whole =
        core::convertTo<core::ddB>(core::truncateTo<core::dB>(exact));
    if (kPlaybackMaxVolume.value() < exact || whole != exact) {
        return std::unexpected(AlarmError::BadVolume);
    }
    return {};
}

/// Time from the start of Monday to that time of that weekday.
// uses-cert: stamp GOLD 62DE-62F1-2E00-B7A3
core::Delay<minute> sinceMonday(int weekday, HourOfDay hour,
                                MinuteOfHour minuteOfHour) noexcept
{
    return kOneDay * weekday + kOneHour * hour.value() +
           core::Delay<minute>{minuteOfHour.value()};
}

}  // namespace

// uses-cert: stamp GOLD 4C01-B839-F7A4-9BF6
std::expected<AlarmTime, AlarmError> AlarmTime::make(int hour, int minute,
                                                     int days) noexcept
{
    const auto checkedHour = HourOfDay::make(hour);
    if (!checkedHour) {
        return std::unexpected(AlarmError::BadHour);
    }
    const auto checkedMinute = MinuteOfHour::make(minute);
    if (!checkedMinute) {
        return std::unexpected(AlarmError::BadMinute);
    }
    const auto checkedDays = WeekdayMask::make(days);
    if (!checkedDays) {
        return std::unexpected(AlarmError::BadDays);
    }
    return AlarmTime{*checkedHour, *checkedMinute, *checkedDays};
}

// uses-cert: stamp GOLD 228F-7C41-7D76-7303
std::expected<AlarmSound, AlarmError> AlarmSound::make(
    core::Level<core::dB> volume, core::Delay<svc::minute> duration,
    core::Delay<core::s> fadeIn) noexcept
{
    const auto level =
        core::VolumeLevel::make(core::convertTo<core::ddB>(volume));
    if (!level || !checkVolume(*level)) {
        return std::unexpected(AlarmError::BadVolume);
    }
    const auto checkedDuration = AlarmDuration::make(duration);
    if (!checkedDuration) {
        return std::unexpected(AlarmError::BadDuration);
    }
    const auto checkedFade = FadeIn::make(fadeIn);
    if (!checkedFade) {
        return std::unexpected(AlarmError::BadFadeIn);
    }
    return AlarmSound{*level, *checkedDuration, *checkedFade};
}

// uses-cert: stamp GOLD E59E-E18E-D436-16DF
std::expected<Alarm, AlarmError> Alarm::create(const AlarmSpec& spec)
{
    if (const auto station = checkStation(spec); !station) {
        return std::unexpected(station.error());
    }
    if (const auto sound = checkVolume(spec.sound.volume); !sound) {
        return std::unexpected(sound.error());
    }
    return Alarm(spec);
}

// uses-cert: stamp GOLD B738-4809-A143-6959
const AlarmSpec& Alarm::spec() const noexcept { return spec_; }

// uses-cert: stamp GOLD DA6E-818E-A75B-501D
std::optional<core::Delay<core::s>> Alarm::timeUntil(
    LocalTime now) const noexcept
{
    if (spec_.state == AlarmState::Disabled) {
        return std::nullopt;
    }
    const core::Delay<minute> from = sinceMonday(
        static_cast<int>(now.weekday), now.hour, now.minute);
    core::Delay<minute> nearest = kOneWeek;
    for (int day = 0; day < kDaysPerWeek; ++day) {
        if ((spec_.time.days.value() >> day) & 1) {
            const core::Delay<minute> at =
                sinceMonday(day, spec_.time.hour, spec_.time.minute);
            const core::Delay<minute> wait = at - from + kOneWeek;
            nearest = std::min(
                nearest, core::Delay<minute>{wait.value() % kOneWeek.value()});
        }
    }
    return core::convertTo<core::s>(nearest);
}

// uses-cert: stamp GOLD BDCB-33F4-52C9-4A82
Alarm::Alarm(const AlarmSpec& spec) : spec_(spec) {}

}  // namespace svc
