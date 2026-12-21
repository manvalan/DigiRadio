// uses-cert: stamp-file GOLD 4D7D-F906-772C-2F4C
/// @file
/// Rounding of a wait to whole ticks.

#include "radio_shell/radio_delay.hpp"

namespace radio_shell {

// uses-cert: stamp GOLD 8241-A1E3-13A1-6F35
RadioDelay::RadioDelay(IRtosTickApi& rtos) noexcept : rtos_(rtos) {}

// uses-cert: stamp GOLD 4CE7-7475-B744-85B2
void RadioDelay::waitMs(std::uint32_t ms)
{
    const std::uint32_t period = rtos_.tickPeriodMs();
    // Not (ms + period - 1) / period: that sum overflows at the longest wait.
    const std::uint32_t started = ms % period == 0 ? 0 : 1;
    rtos_.delayTicks(ms / period + started);
}

}  // namespace radio_shell
