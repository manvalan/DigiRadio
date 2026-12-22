// uses-cert: stamp-file GOLD 7FCC-AB12-1219-44ED
/// @file
/// Port that decides whether the analog domain may power on by itself.
#pragma once

#include <cstdint>

namespace power {

/// Rule of the automatic power-on of the analog domain.
// uses-cert: stamp GOLD 1F41-5C3D-D663-F147
class IAnalogAutoPolicy {
public:
    /// Lets the concrete policy release its resources.
    virtual ~IAnalogAutoPolicy() = default;

    /// True when the stored preference and every safety condition allow the
    /// domain to power on without a new command. Changes nothing.
    [[nodiscard]] virtual bool mayAutoEnable(std::uint32_t nowMs) const = 0;

protected:
    /// Only concrete policies are built; a policy is not copied.
    IAnalogAutoPolicy() = default;
    IAnalogAutoPolicy(const IAnalogAutoPolicy&) = delete;
    IAnalogAutoPolicy& operator=(const IAnalogAutoPolicy&) = delete;
};

}  // namespace power
