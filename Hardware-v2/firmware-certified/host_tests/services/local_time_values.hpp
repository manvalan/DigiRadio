// uses-cert: stamp-file GOLD 4999-F8F7-D8EA-2FBE
/// @file
/// Local times written by the tests.
#pragma once

#include "svc/local_time.hpp"

namespace svc_test {

/// That hour and minute of the weekday; both must be in range.
// uses-cert: stamp GOLD 7A29-94F4-9105-23E4
inline svc::LocalTime localAt(svc::Weekday weekday, int hour, int minute)
{
    return {weekday, *svc::HourOfDay::make(hour),
            *svc::MinuteOfHour::make(minute)};
}

}  // namespace svc_test
