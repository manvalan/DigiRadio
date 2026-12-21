// uses-cert: stamp-file GOLD E0D7-E950-3796-40F0
/// @file
/// Checks of an alarm.

#include "svc/alarm.hpp"

#include <expected>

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

}  // namespace

// uses-cert: stamp GOLD A147-E3F9-95C5-637F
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

// uses-cert: stamp GOLD 3EB4-5F07-F3DE-16AF
const AlarmSpec& Alarm::spec() const noexcept { return spec_; }

// uses-cert: stamp GOLD A31C-3997-366E-D595
Alarm::Alarm(const AlarmSpec& spec) : spec_(spec) {}

}  // namespace svc
