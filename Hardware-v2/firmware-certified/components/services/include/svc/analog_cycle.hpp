// uses-cert: stamp-file GOLD C7CE-1770-D1B2-D074
/// @file
/// Port that tells whether and how often the analog supply was switched on.
#pragma once

#include "core/power_epoch.hpp"

namespace svc {

/// Read-only view of the analog supply. It cannot switch it.
// uses-cert: stamp GOLD B662-9F4F-DFA1-6926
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
