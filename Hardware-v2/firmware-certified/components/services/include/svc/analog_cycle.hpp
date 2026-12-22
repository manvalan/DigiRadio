// uses-cert: stamp-file GOLD E689-8419-F909-099B
/// @file
/// Port that tells whether and how often the analog supply was switched on.
#pragma once

#include "core/power_epoch.hpp"

namespace svc {

/// Read-only view of the analog supply. It cannot switch it.
// uses-cert: stamp GOLD AEFE-A6BB-96E3-AA7B
class IAnalogCycle {
public:
    /// Lets the concrete view release its resources.
    virtual ~IAnalogCycle() = default;

    /// True while the analog supply is on.
    [[nodiscard]] virtual bool analogOn() const = 0;

    /// The epoch of the supply; it changes at every new switch-on.
    [[nodiscard]] virtual core::PowerEpoch powerCycles() const = 0;
};

}  // namespace svc
