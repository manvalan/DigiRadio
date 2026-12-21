// uses-cert: stamp-file GOLD BDEB-39D2-4C3D-DADC
/// @file
/// Conversion between calendar dates and days from 1970-01-01.
#pragma once

#include <cstdint>

namespace svc {

/// A date of the Gregorian calendar.
// uses-cert: stamp GOLD 5BB8-31D1-C645-7488
struct CivilDate {
    int year;
    unsigned month;
    unsigned day;
};

/// Days from 1970-01-01 to the date; negative before it.
[[nodiscard]] std::int64_t daysFromCivil(const CivilDate& date);

}  // namespace svc
