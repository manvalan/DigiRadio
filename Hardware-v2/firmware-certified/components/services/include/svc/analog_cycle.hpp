// uses-cert: stamp-file GOLD F577-B5DB-40B5-0643
/// @file
/// Port that tells whether and how often the analog supply was switched on.
#pragma once

#include <cstdint>

namespace svc {

/// Read-only view of the analog supply. It cannot switch it.
// uses-cert: stamp GOLD 3B74-1F20-0043-1077
class IAnalogCycle {
public:
    /// Lets the concrete view release its resources.
    virtual ~IAnalogCycle() = default;

    /// True while the analog supply is on.
    [[nodiscard]] virtual bool analogOn() const = 0;

    /// A number that changes at every new switch-on.
    [[nodiscard]] virtual std::uint32_t powerCycles() const = 0;
};

}  // namespace svc
