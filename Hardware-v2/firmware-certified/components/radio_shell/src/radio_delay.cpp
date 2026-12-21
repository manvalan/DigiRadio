// uses-cert: stamp-file GOLD 57D4-3B05-5FBF-A8FA
/// @file
/// Rounding of a wait to whole ticks.

#include "radio_shell/radio_delay.hpp"

#include <limits>

namespace radio_shell {

// uses-cert: stamp GOLD 8E3B-A13F-8B0C-0904
RadioDelay::RadioDelay(IRtosTickApi& rtos) noexcept : rtos_(rtos) {}

// uses-cert: stamp GOLD 19CF-22E2-D1C7-34F6
void RadioDelay::waitMs(std::uint32_t ms)
{
    const std::uint32_t period = rtos_.tickPeriodMs();
    // Not (ms + period - 1) / period: that sum overflows at the longest wait.
    const std::uint32_t started = ms % period == 0 ? 0 : 1;
    const std::uint32_t whole = ms / period + started;
    // n ticks last more than n - 1 only: the spare tick makes the wait last
    // at least ms.
    const bool spare =
        ms != 0 && whole < std::numeric_limits<std::uint32_t>::max();
    rtos_.delayTicks(whole + (spare ? 1 : 0));
}

}  // namespace radio_shell
