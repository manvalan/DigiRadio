// uses-cert: stamp-file GOLD 5585-FB59-1224-6C18
/// @file
/// Port that tells whether the analog supply is usable and which power-on
/// it is, for the platform's own drivers.
#pragma once

#include "core/power_epoch.hpp"

namespace platform {

/// Read-only view of the analog supply. It cannot switch it.
// uses-cert: stamp GOLD 63EB-B5C6-7BB7-9F30
class IPowerEpochSource {
public:
    /// Lets the concrete source release its resources.
    virtual ~IPowerEpochSource() = default;

    /// True while the analog pins may be used.
    [[nodiscard]] virtual bool analogOn() const = 0;

    /// Which power-on of the supply is the current one.
    [[nodiscard]] virtual core::PowerEpoch powerEpoch() const = 0;
};

}  // namespace platform
