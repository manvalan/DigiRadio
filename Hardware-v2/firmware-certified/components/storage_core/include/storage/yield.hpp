// uses-cert: stamp-file GOLD 4EC3-978B-B53E-613B
/// @file
/// What a driver needs from the scheduler to wait without blocking it.
#pragma once

#include <cstdint>

namespace storage {

/// Gives the processor away during a long wait.
// uses-cert: stamp GOLD B4E1-9438-B579-1DB0
class IYield {
public:
    /// Lets the concrete object release its resources.
    virtual ~IYield() = default;

    /// Blocks the calling task for about ms and lets other tasks run,
    /// the idle task included. A busy wait or a delay of zero ticks does
    /// not satisfy this.
    virtual void yieldFor(std::uint32_t ms) = 0;

protected:
    /// Only concrete objects are built.
    IYield() = default;
    IYield(const IYield&) = delete;
    IYield& operator=(const IYield&) = delete;
};

/// Monotonic millisecond clock. It may wrap around.
// uses-cert: stamp GOLD 6C13-9667-C3B2-5BD4
class IClock {
public:
    /// Lets the concrete object release its resources.
    virtual ~IClock() = default;

    /// Milliseconds since an arbitrary origin.
    [[nodiscard]] virtual std::uint32_t nowMs() const = 0;

protected:
    /// Only concrete objects are built.
    IClock() = default;
    IClock(const IClock&) = delete;
    IClock& operator=(const IClock&) = delete;
};

}  // namespace storage
