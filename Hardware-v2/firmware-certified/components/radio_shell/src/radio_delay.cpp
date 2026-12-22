// uses-cert: stamp-file GOLD 591A-A07E-E1A3-4CF7
/// @file
/// Rounding of a wait to whole ticks.

#include "radio_shell/radio_delay.hpp"

#include <limits>

namespace radio_shell {

// uses-cert: stamp GOLD F042-3B92-9A34-53C7
RadioDelay::RadioDelay(IRtosTickApi& rtos) noexcept : rtos_(rtos) {}

// uses-cert: stamp GOLD 403B-29B1-8094-0F2C
void RadioDelay::wait(core::Delay<core::ms> duration)
{
    const auto ms = static_cast<std::uint32_t>(duration.value());
    const auto period =
        static_cast<std::uint32_t>(rtos_.tickPeriod().value());
    // Not (ms + period - 1) / period: that sum overflows at the longest wait.
    const std::uint32_t started = ms % period == 0 ? 0 : 1;
    const std::uint32_t whole = ms / period + started;
    // n ticks last more than n - 1 only: the spare tick makes the wait last
    // at least ms.
    const bool spare =
        ms != 0 && whole < std::numeric_limits<std::uint32_t>::max();
    rtos_.delayTicks(TickCount{whole + (spare ? 1 : 0)});
}

}  // namespace radio_shell
