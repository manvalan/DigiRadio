// uses-cert: stamp-file GOLD ECD7-C9D1-34FD-C585
/// @file
/// Port that tells whether and how often the analog supply was switched on.
#pragma once

#include "core/power_epoch.hpp"

namespace svc {

/// Read-only view of the analog supply. It cannot switch it.
// uses-cert: stamp GOLD B5EA-F02B-0538-39F8
class IAnalogCycle {
public:
    /// Lets the concrete view release its resources.
    virtual ~IAnalogCycle() = default;

    /// True while the analog supply is on.
    [[nodiscard]] virtual bool analogOn() const = 0;

    /// Which power-on of the supply is the current one.
    [[nodiscard]] virtual core::PowerEpoch powerEpoch() const = 0;
};

}  // namespace svc
