// uses-cert: stamp-file GOLD D4CE-7F26-E4D8-F127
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
// uses-cert: stamp GOLD 2C14-20E8-DFA9-D61B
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

/// Time from the start of Monday to that time of that weekday.
// uses-cert: stamp GOLD A114-7B70-E2FB-2AF6
core::Delay<minute> sinceMonday(int weekday, HourOfDay hour,
                                MinuteOfHour minuteOfHour) noexcept
{
    return kOneDay * weekday + kOneHour * hour.value() +
           core::Delay<minute>{minuteOfHour.value()};
}

}  // namespace

// uses-cert: stamp GOLD 2C27-D730-8D27-ACDE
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

// uses-cert: stamp GOLD 0524-B4CD-5300-1F6F
std::expected<AlarmSound, AlarmError> AlarmSound::make(
    core::Level<core::ddB> volume, core::Delay<svc::minute> duration,
    core::Delay<core::s> fadeIn) noexcept
{
    const auto level = core::VolumeLevel::make(volume);
    if (!level) {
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

// uses-cert: stamp GOLD 8728-20AC-0E8E-CB90
std::expected<Alarm, AlarmError> Alarm::create(const AlarmSpec& spec)
{
    if (const auto station = checkStation(spec); !station) {
        return std::unexpected(station.error());
    }
    return Alarm(spec);
}

// uses-cert: stamp GOLD 4FFA-169A-E6F7-7DF4
const AlarmSpec& Alarm::spec() const noexcept { return spec_; }

// uses-cert: stamp GOLD 8C0F-BEE6-EB54-6E2C
AlarmOccursOn Alarm::occursOn(Weekday day) const noexcept
{
    const int bit = (spec_.time.days.value() >> static_cast<int>(day)) & 1;
    return bit == 1 ? AlarmOccursOn::Yes : AlarmOccursOn::No;
}

// uses-cert: stamp GOLD A439-5056-3C21-F199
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
        if (occursOn(static_cast<Weekday>(day)) == AlarmOccursOn::Yes) {
            const core::Delay<minute> at =
                sinceMonday(day, spec_.time.hour, spec_.time.minute);
            const core::Delay<minute> wait = at - from + kOneWeek;
            nearest = std::min(
                nearest, core::Delay<minute>{wait.value() % kOneWeek.value()});
        }
    }
    return core::convertTo<core::s>(nearest);
}

// uses-cert: stamp GOLD 58F3-619B-6E4B-67AA
Alarm::Alarm(const AlarmSpec& spec) : spec_(spec) {}

}  // namespace svc
