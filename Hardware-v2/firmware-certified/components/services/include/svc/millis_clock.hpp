// uses-cert: stamp-file GOLD 802B-4EB6-A8F0-0E7A
/// @file
/// Port to the time since boot, until core has its monotonic clock.
#pragma once

#include "core/point.hpp"

namespace svc {

/// A clock that only goes forward.
// uses-cert: stamp GOLD 7237-97DB-C13C-9190
class IMillisClock {
public:
    /// Lets the concrete clock release its resources.
    virtual ~IMillisClock() = default;

    /// The time since boot.
    [[nodiscard]] virtual core::Instant<core::ms> now() const = 0;
};

}  // namespace svc
