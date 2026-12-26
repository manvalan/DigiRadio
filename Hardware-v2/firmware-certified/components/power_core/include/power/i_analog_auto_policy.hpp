// uses-cert: stamp-file GOLD 3C52-455C-B949-8618
/// @file
/// Port that decides whether the analog domain may power on by itself.
#pragma once

#include "core/point.hpp"

namespace power {

/// Rule of the automatic power-on of the analog domain.
// uses-cert: stamp GOLD F7E0-4606-B582-AC39
class IAnalogAutoPolicy {
public:
    /// Lets the concrete policy release its resources.
    virtual ~IAnalogAutoPolicy() = default;

    /// True when the stored preference and every safety condition allow the
    /// boot preset to power the domain on without a new command. False for
    /// the rest of the boot once the preset is used or cancelled. Changes
    /// nothing.
    [[nodiscard]] virtual bool mayAutoEnable(
        core::Instant<core::ms> now) const = 0;

    /// The same for an alarm, which the end of the boot preset does not
    /// stop. Changes nothing.
    [[nodiscard]] virtual bool mayAlarmEnable(
        core::Instant<core::ms> now) const = 0;

    /// True when an active alarm, the preset of the user, may power the
    /// domain on whatever the stored preference. Changes nothing.
    [[nodiscard]] virtual bool mayAlarmPowerOn(
        core::Instant<core::ms> now) const = 0;

protected:
    /// Only concrete policies are built; a policy is not copied.
    IAnalogAutoPolicy() = default;
    IAnalogAutoPolicy(const IAnalogAutoPolicy&) = delete;
    IAnalogAutoPolicy& operator=(const IAnalogAutoPolicy&) = delete;
};

}  // namespace power
