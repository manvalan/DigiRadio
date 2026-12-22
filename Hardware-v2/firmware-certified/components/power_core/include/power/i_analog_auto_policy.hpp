// uses-cert: stamp-file GOLD EE87-8E77-48BC-E1F0
/// @file
/// Port that decides whether the analog domain may power on by itself.
#pragma once

#include "core/point.hpp"

namespace power {

/// Rule of the automatic power-on of the analog domain.
// uses-cert: stamp GOLD 8581-5ACA-721E-78EC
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

protected:
    /// Only concrete policies are built; a policy is not copied.
    IAnalogAutoPolicy() = default;
    IAnalogAutoPolicy(const IAnalogAutoPolicy&) = delete;
    IAnalogAutoPolicy& operator=(const IAnalogAutoPolicy&) = delete;
};

}  // namespace power
