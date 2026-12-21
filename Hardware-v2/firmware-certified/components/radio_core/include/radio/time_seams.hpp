// uses-cert: stamp-file GOLD D758-97DD-B0DD-7EC5
/// @file
/// Time as the radio code sees it, injected so that the waits run on the
/// build machine.
#pragma once

#include <cstdint>

namespace radio {

/// Source of the uptime on 64 bits, so that a deadline never wraps. A read
/// changes nothing.
// uses-cert: stamp GOLD 8FC0-3857-7B8E-04C2
class IClockMs {
public:
    /// Lets the concrete clock release its resources.
    virtual ~IClockMs() = default;

    /// Milliseconds since the boot, at the moment of the read.
    [[nodiscard]] virtual std::uint64_t nowMs() const = 0;
};

/// Pause of the calling task.
// uses-cert: stamp GOLD 2E7D-057E-F93A-2BD0
class IDelay {
public:
    /// Lets the concrete delay release its resources.
    virtual ~IDelay() = default;

    /// Returns after at least ms milliseconds.
    virtual void waitMs(std::uint32_t ms) = 0;
};

}  // namespace radio
