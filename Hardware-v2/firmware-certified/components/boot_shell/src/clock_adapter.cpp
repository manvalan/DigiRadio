// uses-cert: stamp-file GOLD 63FB-A60B-E41A-601A
/// @file
/// Conversion of the timer reading into the instant the board counts in.

#include "boot_shell/clock_adapter.hpp"

#include <cstdint>

namespace boot_shell {

/// The timer is read in microseconds; the board counts milliseconds.
// uses-cert: stamp GOLD CF81-C18E-894B-FA73
ClockAdapter::ClockAdapter(const IEspClockApi& timer) noexcept
    : timer_(timer)
{
}

/// Whole milliseconds since the boot, on 64 bits. The sub-millisecond part
/// is dropped, so the clock never runs ahead of the timer.
// uses-cert: stamp GOLD 171E-6A34-EDF2-089A
core::Instant<core::ms> ClockAdapter::now() const
{
    const core::Delay<core::us> elapsed{
        static_cast<std::int64_t>(timer_.microsSinceBoot())};
    return core::Instant<core::ms>{core::truncateTo<core::ms>(elapsed)};
}

}  // namespace boot_shell
