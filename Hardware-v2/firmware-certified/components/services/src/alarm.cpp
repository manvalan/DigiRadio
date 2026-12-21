// uses-cert: stamp-file GOLD 9218-E46C-42D1-C64A
/// @file
/// Checks of an alarm.

#include "svc/alarm.hpp"

#include <algorithm>
#include <cstdint>
#include <expected>
#include <optional>

namespace svc {

namespace {

/// True when the value is from the lowest to the highest, both included.
// uses-cert: stamp GOLD EF65-50BC-4AA6-E614
bool isWithin(int value, int lowest, int highest) noexcept
{
    return value >= lowest && value <= highest;
}

/// Checks the hour, the minute and the weekdays.
// uses-cert: stamp GOLD 5979-BBCF-35A6-C97F
std::expected<void, AlarmError> checkTime(const AlarmTime& time) noexcept
{
    if (!isWithin(time.hour, 0, kMaxAlarmHour)) {
        return std::unexpected(AlarmError::BadHour);
    }
    if (!isWithin(time.minute, 0, kMaxAlarmMinute)) {
        return std::unexpected(AlarmError::BadMinute);
    }
    if (!isWithin(time.daysMask, 1, kAllWeekdaysMask)) {
        return std::unexpected(AlarmError::BadDays);
    }
    return {};
}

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

/// Checks the volume, the duration and the fade-in.
// uses-cert: stamp GOLD 6AD2-6629-7607-5515
std::expected<void, AlarmError> checkSound(const AlarmSound& sound) noexcept
{
    if (!isWithin(sound.volumeDb, kVolumeMinDb, kVolumeMaxDb)) {
        return std::unexpected(AlarmError::BadVolume);
    }
    if (!isWithin(sound.durationMinutes, 0, kMaxAlarmDurationMinutes)) {
        return std::unexpected(AlarmError::BadDuration);
    }
    if (!isWithin(sound.fadeInSeconds, 0, kMaxAlarmFadeInSeconds)) {
        return std::unexpected(AlarmError::BadFadeIn);
    }
    return {};
}

/// Minutes from the start of Monday to that time of that weekday.
// uses-cert: stamp GOLD B9C1-B18F-47DC-C8E6
std::uint32_t minuteOfWeek(std::uint32_t weekday, int hour,
                           int minute) noexcept
{
    return weekday * kMinutesPerDay +
           static_cast<std::uint32_t>(hour) * kMinutesPerHour +
           static_cast<std::uint32_t>(minute);
}

}  // namespace

// uses-cert: stamp GOLD DBC4-FA5A-64A2-59F1
std::expected<Alarm, AlarmError> Alarm::create(const AlarmSpec& spec)
{
    if (const auto time = checkTime(spec.time); !time) {
        return std::unexpected(time.error());
    }
    if (const auto station = checkStation(spec); !station) {
        return std::unexpected(station.error());
    }
    if (const auto sound = checkSound(spec.sound); !sound) {
        return std::unexpected(sound.error());
    }
    return Alarm(spec);
}

// uses-cert: stamp GOLD 2046-18D4-F4C9-7574
const AlarmSpec& Alarm::spec() const noexcept { return spec_; }

// uses-cert: stamp GOLD BF5F-06A3-2D0C-73DC
std::optional<std::uint32_t> Alarm::minutesFrom(LocalTime now) const noexcept
{
    if (spec_.state == AlarmState::Disabled) {
        return std::nullopt;
    }
    const std::uint32_t from =
        minuteOfWeek(static_cast<std::uint32_t>(now.weekday),
                     now.hour.value(), now.minute.value());
    std::uint32_t nearest = kMinutesPerWeek;
    for (std::uint32_t day = 0; day < kDaysPerWeek; ++day) {
        if ((static_cast<std::uint32_t>(spec_.time.daysMask) >> day) & 1U) {
            const std::uint32_t at =
                minuteOfWeek(day, spec_.time.hour, spec_.time.minute);
            nearest = std::min(
                nearest, (at + kMinutesPerWeek - from) % kMinutesPerWeek);
        }
    }
    return nearest;
}

// uses-cert: stamp GOLD 20E5-4B2E-8D77-C540
Alarm::Alarm(const AlarmSpec& spec) : spec_(spec) {}

}  // namespace svc
