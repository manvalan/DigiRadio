// uses-cert: stamp-file GOLD 616C-7B4E-3AB9-3246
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

}  // namespace svc
