// uses-cert: stamp-file GOLD 62D0-FB6C-4D4E-BE08
/// @file
/// The local calendar, on the types of std::chrono.

#include "svc/alarm_local_time.hpp"

#include <chrono>

namespace svc {

// uses-cert: stamp GOLD F330-1630-5C0D-B11C
LocalStamp LocalStamp::of(LocalDay day, HourOfDay hour,
                          MinuteOfHour minuteOfHour) noexcept
{
    const unsigned fromMonday =
        std::chrono::weekday{day}.iso_encoding() - 1;
    return {day, {static_cast<Weekday>(fromMonday), hour, minuteOfHour}};
}

// uses-cert: stamp GOLD D052-C24A-48F9-8E74
LocalDay LocalStamp::day() const noexcept { return day_; }

// uses-cert: stamp GOLD 0ECC-0AAC-1B69-E325
LocalTime LocalStamp::time() const noexcept { return time_; }

// uses-cert: stamp GOLD C9A5-09A3-7CCC-663F
LocalStamp::LocalStamp(LocalDay day, LocalTime time) noexcept
    : day_(day), time_(time)
{
}

// uses-cert: stamp GOLD 1AA1-3C56-D9D6-FA3A
LocalMinute localMinuteOf(const LocalStamp& stamp) noexcept
{
    const LocalTime time = stamp.time();
    const std::chrono::minutes since =
        stamp.day().time_since_epoch() +
        std::chrono::hours{time.hour.value()} +
        std::chrono::minutes{time.minute.value()};
    return LocalMinute{core::Delay<minute>{since.count()}};
}

// uses-cert: stamp GOLD 161C-B5AE-2721-650F
LocalStamp localStampOf(LocalMinute at) noexcept
{
    const std::chrono::local_time<std::chrono::minutes> instant{
        std::chrono::minutes{at.fromOrigin().value()}};
    const auto day = std::chrono::floor<std::chrono::days>(instant);
    const std::chrono::hh_mm_ss inDay{instant - day};
    // Both fields are in range: they are the parts of less than one day.
    return LocalStamp::of(
        day, *HourOfDay::make(static_cast<int>(inDay.hours().count())),
        *MinuteOfHour::make(static_cast<int>(inDay.minutes().count())));
}

}  // namespace svc
