// uses-cert: stamp-file GOLD EB44-E426-6379-02EA
/// @file
/// Time of Rome: summer time between the two change Sundays.

#include "svc/rome_time.hpp"

#include <chrono>

#include "svc/clock_constants.hpp"

namespace svc {
namespace {

/// The instant as std::chrono sees it.
// uses-cert: stamp GOLD 05C3-BE21-BAD4-AF60
std::chrono::sys_seconds sysTime(UtcTime utc)
{
    return std::chrono::sys_seconds{core::toChrono(utc.fromOrigin())};
}

/// UTC instant of the change in the last Sunday of a change month.
// uses-cert: stamp GOLD FD27-18C1-F7A5-2B4B
std::chrono::sys_seconds changeInstant(std::chrono::year year,
                                       std::chrono::month month)
{
    const std::chrono::sys_days sunday{
        year / month / std::chrono::Sunday[std::chrono::last]};
    return sunday + core::toChrono(kDstChangeUtc);
}

/// Weekday, hour and minute of an instant of local time.
// uses-cert: stamp GOLD 6A51-66C8-5E12-5523
LocalTime splitLocal(std::chrono::sys_seconds local)
{
    const auto day = std::chrono::floor<std::chrono::days>(local);
    const std::chrono::hh_mm_ss inDay{local - day};
    const unsigned fromMonday =
        std::chrono::weekday{day}.iso_encoding() - 1;
    // Both fields are in range: they are the parts of less than one day.
    return {static_cast<Weekday>(fromMonday),
            *HourOfDay::make(static_cast<int>(inDay.hours().count())),
            *MinuteOfHour::make(static_cast<int>(inDay.minutes().count()))};
}

}  // namespace

// uses-cert: stamp GOLD 5962-E717-1172-54BC
bool RomeTime::isSummer(UtcTime utc)
{
    const std::chrono::sys_seconds instant = sysTime(utc);
    const std::chrono::year_month_day date{
        std::chrono::floor<std::chrono::days>(instant)};
    return instant >= changeInstant(date.year(), kDstStartMonth) &&
           instant < changeInstant(date.year(), kDstEndMonth);
}

// uses-cert: stamp GOLD 1401-4C15-10D9-049E
LocalTime RomeTime::fromUtc(UtcTime utc)
{
    const auto offset = isSummer(utc) ? kRomeSummerOffset : kRomeWinterOffset;
    return splitLocal(sysTime(utc + offset));
}

}  // namespace svc
