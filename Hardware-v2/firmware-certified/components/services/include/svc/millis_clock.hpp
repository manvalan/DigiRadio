// uses-cert: stamp-file GOLD E0A5-0BC8-EFE5-1742
/// @file
/// Port to the time since boot, until core has its monotonic clock.
#pragma once

#include "core/point.hpp"

namespace svc {

/// A clock that only goes forward.
// uses-cert: stamp GOLD EACE-2EAF-7349-B543
class IMillisClock {
public:
    /// Lets the concrete clock release its resources.
    virtual ~IMillisClock() = default;

    /// The time since boot.
    [[nodiscard]] virtual core::Instant<core::ms> now() const = 0;
};

}  // namespace svc
