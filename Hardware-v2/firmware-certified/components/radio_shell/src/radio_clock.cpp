// uses-cert: stamp-file GOLD 7044-BF1F-4D0F-7ECB
/// @file
/// Conversion of the timer reading into the uptime of the radio code.

#include "radio_shell/radio_clock.hpp"

#include "core/point.hpp"

namespace radio_shell {

// uses-cert: stamp GOLD 405D-D5F4-3AD4-840E
RadioClock::RadioClock(const boot_shell::IEspClockApi& timer) noexcept
    : timer_(timer)
{
}

// uses-cert: stamp GOLD A53F-C4C9-57B2-907A
std::uint64_t RadioClock::nowMs() const
{
    const core::Delay<core::us> elapsed{
        static_cast<std::int64_t>(timer_.microsSinceBoot())};
    return static_cast<std::uint64_t>(
        core::truncateTo<core::ms>(elapsed).value());
}

}  // namespace radio_shell
