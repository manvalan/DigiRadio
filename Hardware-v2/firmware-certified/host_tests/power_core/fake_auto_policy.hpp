// uses-cert: stamp-file GOLD E3C1-3C5C-3150-3D39
/// @file
/// Fake of the automatic power-on policy: each answer is set by the test.
#pragma once

#include "power/i_analog_auto_policy.hpp"

namespace power_test {

/// A policy whose three answers the test sets; all false until then.
// uses-cert: stamp GOLD 96E8-9D22-96D8-683F
class FakeAutoPolicy final : public power::IAnalogAutoPolicy {
public:
    /// The answer for the boot preset.
    // uses-cert: stamp GOLD 1447-046A-E6FA-3AB3
    [[nodiscard]] bool mayAutoEnable(
        core::Instant<core::ms> /*now*/) const override
    {
        return autoEnable;
    }

    /// The answer for an alarm under the preference.
    // uses-cert: stamp GOLD FD4C-3351-08F2-1AE3
    [[nodiscard]] bool mayAlarmEnable(
        core::Instant<core::ms> /*now*/) const override
    {
        return alarmEnable;
    }

    /// The answer for the power-on of an active alarm.
    // uses-cert: stamp GOLD F39D-12CE-5BB6-31A1
    [[nodiscard]] bool mayAlarmPowerOn(
        core::Instant<core::ms> /*now*/) const override
    {
        return alarmPowerOn;
    }

    /// What mayAutoEnable says.
    bool autoEnable{false};
    /// What mayAlarmEnable says.
    bool alarmEnable{false};
    /// What mayAlarmPowerOn says.
    bool alarmPowerOn{false};
};

}  // namespace power_test
