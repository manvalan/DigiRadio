// uses-cert: stamp-file GOLD DFE6-6DFB-3FDA-3EE0
/// @file
/// Interface that tells how long the board has been running.
#pragma once

#include <cstdint>

namespace boot {

/// Source of the uptime of the board. A read changes nothing. The boot logic
/// asks the clock instead of reading the timer, so it stays testable on the
/// build machine.
// uses-cert: stamp GOLD EE29-403E-6EE8-E559
class IClock {
public:
    /// Lets the concrete clock release its resources.
    virtual ~IClock() = default;

    /// Milliseconds since the boot, at the moment of the read.
    [[nodiscard]] virtual std::uint32_t nowMs() const = 0;
};

}  // namespace boot
