// uses-cert: stamp-file GOLD FEBB-6506-BB7D-CB39
/// @file
/// Time of Rome: summer time between the two change Sundays.

#include "svc/rome_time.hpp"

#include "svc/civil_calendar.hpp"
#include "svc/clock_constants.hpp"
#include "svc/floor_math.hpp"

namespace svc {
namespace {

/// Days from the Sunday before (or the Sunday itself) to the day.
// uses-cert: stamp GOLD 1E56-19C1-29A8-FB9E
std::int64_t daysAfterSunday(std::int64_t days)
{
    return floorMod(days + kEpochWeekday + 1, kDaysPerWeek);
}

/// UTC instant of the change in the last Sunday of a change month.
// uses-cert: stamp GOLD A509-E3D4-AA88-F0B1
std::int64_t changeInstant(int year, unsigned month)
{
    const std::int64_t last =
        daysFromCivil({year, month, kDaysInDstMonth});
    const std::int64_t sunday = last - daysAfterSunday(last);
    return sunday * kSecondsPerDay + kDstChangeUtcHour * kSecondsPerHour;
}

/// Weekday, hour and minute of a count of seconds of local time.
// uses-cert: stamp GOLD A57C-4A02-06E9-C4BE
LocalTime splitLocal(std::int64_t localSeconds)
{
    const std::int64_t days = floorDiv(localSeconds, kSecondsPerDay);
    const std::int64_t inDay = floorMod(localSeconds, kSecondsPerDay);
    return {static_cast<std::uint8_t>(
                floorMod(days + kEpochWeekday, kDaysPerWeek)),
            static_cast<std::uint8_t>(inDay / kSecondsPerHour),
            static_cast<std::uint8_t>(inDay % kSecondsPerHour /
                                      kSecondsPerMinute)};
}

}  // namespace

// uses-cert: stamp GOLD 9DA0-B80A-FCFE-B3E2
bool RomeTime::isSummer(std::int64_t epochSeconds)
{
    const int year =
        civilFromDays(floorDiv(epochSeconds, kSecondsPerDay)).year;
    return epochSeconds >= changeInstant(year, kDstStartMonth) &&
           epochSeconds < changeInstant(year, kDstEndMonth);
}

// uses-cert: stamp GOLD 244C-08C3-881B-70C6
LocalTime RomeTime::fromUtc(std::int64_t epochSeconds)
{
    const std::int64_t offset = isSummer(epochSeconds)
                                    ? kRomeSummerOffsetSeconds
                                    : kRomeWinterOffsetSeconds;
    return splitLocal(epochSeconds + offset);
}

}  // namespace svc
