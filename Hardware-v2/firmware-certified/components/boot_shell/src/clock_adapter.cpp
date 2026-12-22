// uses-cert: stamp-file GOLD 9C39-778B-69C5-39EF
/// @file
/// Conversion of the timer reading into the instant the board counts in.

#include "boot_shell/clock_adapter.hpp"

#include <cstdint>

namespace boot_shell {

/// The timer is read in microseconds; the board counts milliseconds.
// uses-cert: stamp GOLD C791-E7BE-C62A-5D6A
ClockAdapter::ClockAdapter(const IEspClockApi& timer) noexcept
    : timer_(timer)
{
}

/// Whole milliseconds since the boot, on 64 bits. The sub-millisecond part
/// is dropped, so the clock never runs ahead of the timer.
// uses-cert: stamp GOLD 5AED-E248-AD78-781D
core::Instant<core::ms> ClockAdapter::now() const
{
    const core::Delay<core::us> elapsed{
        static_cast<std::int64_t>(timer_.microsSinceBoot())};
    return core::Instant<core::ms>{core::truncateTo<core::ms>(elapsed)};
}

}  // namespace boot_shell
