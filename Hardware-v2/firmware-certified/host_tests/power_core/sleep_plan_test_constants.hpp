// uses-cert: stamp-file GOLD ACEC-6805-3D88-6D8E
/// @file
/// Times of the tests of the decision of the sleep.
#pragma once

#include "core/quantity.hpp"
#include "core/units.hpp"
#include "power/sleep_constants.hpp"

namespace sleep_plan_test {

/// A second, the step around the lead of an alarm.
inline constexpr core::Delay<core::s> kOneS{1};

/// An alarm in eight hours: far enough to sleep.
inline constexpr core::Delay<core::s> kNightAlarm{28800};

/// An alarm a minute after the recheck of the battery would come.
inline constexpr core::Delay<core::s> kAfterRecheck =
    power::kSleepBatteryRecheck + core::Delay<core::s>{60};

}  // namespace sleep_plan_test
