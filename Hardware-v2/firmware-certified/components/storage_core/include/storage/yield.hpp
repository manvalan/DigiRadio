// uses-cert: stamp-file GOLD F68D-B0E3-48DE-48C8
/// @file
/// What a driver needs from the scheduler to wait without blocking it.
#pragma once

#include <cstdint>

namespace storage {

/// Gives the processor away during a long wait.
// uses-cert: stamp GOLD D2B4-CF88-A141-7036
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
// uses-cert: stamp GOLD 7D6E-A9A6-3B62-4DFB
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
