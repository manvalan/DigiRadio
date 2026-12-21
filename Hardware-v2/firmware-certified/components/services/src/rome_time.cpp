// uses-cert: stamp-file GOLD F563-C00E-C857-37EB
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

}  // namespace

// uses-cert: stamp GOLD 5794-795B-C544-A5C2
bool RomeTime::isSummer(std::int64_t epochSeconds)
{
    const int year =
        civilFromDays(floorDiv(epochSeconds, kSecondsPerDay)).year;
    return epochSeconds >= changeInstant(year, kDstStartMonth) &&
           epochSeconds < changeInstant(year, kDstEndMonth);
}

}  // namespace svc
