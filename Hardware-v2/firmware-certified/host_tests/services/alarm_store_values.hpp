// uses-cert: stamp-file GOLD 8A9E-AD10-A847-464B
/// @file
/// The alarms and the expected answers of the tests of the alarm store.
#pragma once

#include <expected>

#include "alarm_test_constants.hpp"
#include "svc/alarm_store_port.hpp"

namespace alarm_test {

/// An alarm that turns the radio off at that hour.
// uses-cert: stamp GOLD 4B13-0013-2D4A-0BCF
inline svc::Alarm offAt(int hour)
{
    svc::AlarmSpec spec;
    spec.action = svc::AlarmAction::TurnOff;
    spec.time.hour = *svc::HourOfDay::make(hour);
    return *svc::Alarm::create(spec);
}

/// A refusal of a store of the alarms.
// uses-cert: stamp GOLD 4A30-8180-D18E-37C4
inline std::expected<void, svc::AlarmStoreError> refused(
    svc::AlarmStoreError error)
{
    return std::unexpected(error);
}

}  // namespace alarm_test
