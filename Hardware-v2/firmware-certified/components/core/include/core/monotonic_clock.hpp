// uses-cert: stamp-file GOLD EB79-8FB9-0C7D-9D38
/// @file
/// Port that tells how long the board has been running.
#pragma once

#include "core/point.hpp"

namespace core {

/// Monotonic clock that counts from the boot on 64 bits, so it does not wrap
/// in the life of the board. A read changes nothing. The logic asks the clock
/// instead of reading a timer, so it stays testable on the build machine.
// uses-cert: stamp GOLD 8250-64AE-FCB0-8B6F
class IMonotonicClock {
public:
    /// Lets the concrete clock release its resources.
    virtual ~IMonotonicClock() = default;

    /// The instant of the read; never earlier than a previous one.
    [[nodiscard]] virtual Instant<ms> now() const = 0;
};

}  // namespace core
