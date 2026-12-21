// uses-cert: stamp-file GOLD EB3C-610F-32AE-57EC
/// @file
/// Conversion between calendar dates and days from 1970-01-01.
#pragma once

#include <cstdint>

namespace svc {

/// A date of the Gregorian calendar.
// uses-cert: stamp GOLD 39F0-2D49-6DE6-0DC3
struct CivilDate {
    int year;
    unsigned month;
    unsigned day;

    /// Same year, month and day.
    bool operator==(const CivilDate&) const = default;
};

/// Days from 1970-01-01 to the date; negative before it.
[[nodiscard]] std::int64_t daysFromCivil(const CivilDate& date);

/// The date that lies the given days after 1970-01-01.
[[nodiscard]] CivilDate civilFromDays(std::int64_t days);

}  // namespace svc
