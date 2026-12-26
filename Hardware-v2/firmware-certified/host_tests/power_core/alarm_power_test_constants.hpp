// uses-cert: stamp-file GOLD FA3F-EE8A-B6FD-AA0D
/// @file
/// Sizes of the truth table of the power-on of an alarm.
#pragma once

namespace power_test {

/// The conditions mayAlarmPowerOn reads: delay, charge, OTA, guard and
/// battery.
constexpr unsigned kAlarmPowerInputs = 5;

/// Every combination of the conditions, one row each.
constexpr unsigned kAlarmPowerRows = 1U << kAlarmPowerInputs;

/// The only row with every condition met.
constexpr unsigned kAlarmPowerAllMet = kAlarmPowerRows - 1U;

}  // namespace power_test
