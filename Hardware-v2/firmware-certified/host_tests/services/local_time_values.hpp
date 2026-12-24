// uses-cert: stamp-file GOLD 6BB4-C35E-D864-D486
/// @file
/// Local times written by the tests.
#pragma once

#include "svc/local_time.hpp"

namespace svc_test {

/// That hour and minute of the weekday; both must be in range.
// uses-cert: stamp GOLD 0792-82CE-8713-780C
inline svc::LocalTime localAt(svc::Weekday weekday, int hour, int minute)
{
    return {weekday, *svc::HourOfDay::make(hour),
            *svc::MinuteOfHour::make(minute)};
}

}  // namespace svc_test
