// uses-cert: stamp-file GOLD 64EF-0441-3758-8316
/// @file
/// Calendar arithmetic (days_from_civil and civil_from_days, by Howard
/// Hinnant). The computation year starts in March, so that the leap day is
/// its last day.

#include "svc/civil_calendar.hpp"

#include "svc/clock_constants.hpp"

namespace svc {
namespace {

/// The era of a computation year, rounding down.
// uses-cert: stamp GOLD 2782-CD69-1277-D4E3
std::int64_t eraOfYear(std::int64_t year)
{
    return (year >= 0 ? year : year - (kYearsPerEra - 1)) / kYearsPerEra;
}

/// Day of the computation year, 0 is 1 March.
// uses-cert: stamp GOLD 960D-37CC-359A-6A9D
std::int64_t dayOfYear(unsigned month, unsigned day)
{
    const unsigned fromMarch =
        month >= kMarch ? month - kMarch : month + kMonthsBeforeMarch;
    return (kDaysPerFiveMonths * fromMarch + 2) / kFiveMonths + day - 1;
}

/// Day of the era of a day of one of its years.
// uses-cert: stamp GOLD F222-0701-FC5C-0691
std::int64_t dayOfEra(std::int64_t yearOfEra, std::int64_t yearDay)
{
    return yearOfEra * kDaysPerYear + yearOfEra / kLeapCycleYears -
           yearOfEra / kCenturyYears + yearDay;
}

/// The era of a day counted from 0000-03-01, rounding down.
// uses-cert: stamp GOLD 2197-55D0-3957-9B8A
std::int64_t eraOfDay(std::int64_t day)
{
    return (day >= 0 ? day : day - kLastDayOfEra) / kDaysPerEra;
}

/// Year of the era that holds the day of the era.
// uses-cert: stamp GOLD 2A96-7F86-96C8-4CD4
std::int64_t yearOfEraOf(std::int64_t inEra)
{
    return (inEra - inEra / kLastDayOfLeapCycle + inEra / kDaysPerCentury -
            inEra / kLastDayOfEra) /
           kDaysPerYear;
}

/// The date of a day of a computation year.
// uses-cert: stamp GOLD 9E99-1AF5-44DD-39A3
CivilDate dateInYear(std::int64_t year, std::int64_t yearDay)
{
    const auto day = static_cast<unsigned>(yearDay);
    const unsigned fromMarch = (kFiveMonths * day + 2) / kDaysPerFiveMonths;
    const unsigned inMonth =
        day - (kDaysPerFiveMonths * fromMarch + 2) / kFiveMonths + 1;
    const unsigned month = fromMarch <= kMonthsBeforeMarch
                               ? fromMarch + kMarch
                               : fromMarch - kMonthsBeforeMarch;
    const std::int64_t civilYear = year + (month < kMarch ? 1 : 0);
    return {static_cast<int>(civilYear), month, inMonth};
}

}  // namespace

// uses-cert: stamp GOLD 2CC9-64D3-D3F2-34BB
std::int64_t daysFromCivil(const CivilDate& date)
{
    const std::int64_t year = date.year - (date.month < kMarch ? 1 : 0);
    const std::int64_t era = eraOfYear(year);
    const std::int64_t inEra = dayOfEra(year - era * kYearsPerEra,
                                        dayOfYear(date.month, date.day));
    return era * kDaysPerEra + inEra - kEpochShiftDays;
}

// uses-cert: stamp GOLD 2F1D-CBC2-C2AC-43FC
CivilDate civilFromDays(std::int64_t days)
{
    const std::int64_t shifted = days + kEpochShiftDays;
    const std::int64_t era = eraOfDay(shifted);
    const std::int64_t inEra = shifted - era * kDaysPerEra;
    const std::int64_t yearOfEra = yearOfEraOf(inEra);
    return dateInYear(yearOfEra + era * kYearsPerEra,
                      inEra - dayOfEra(yearOfEra, 0));
}

}  // namespace svc
