// uses-cert: stamp-file GOLD C474-72D0-1CCA-793B
/// @file
/// Port to the time since boot, until the clock of core replaces it.
#pragma once

#include <cstdint>

namespace svc {

/// A millisecond counter that only goes forward and wraps at 2^32.
// uses-cert: stamp GOLD CEE7-92EB-4542-985D
class IMillisClock {
public:
    /// Lets the concrete clock release its resources.
    virtual ~IMillisClock() = default;

    /// Milliseconds since boot.
    [[nodiscard]] virtual std::uint32_t nowMs() const = 0;
};

}  // namespace svc
