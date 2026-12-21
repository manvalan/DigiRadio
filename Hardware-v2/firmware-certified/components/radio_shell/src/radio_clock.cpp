// uses-cert: stamp-file GOLD BEB6-824B-292F-FCD9
/// @file
/// Conversion of the timer reading into the uptime of the radio code.

#include "radio_shell/radio_clock.hpp"

#include "boot_shell/esp_constants.hpp"

namespace radio_shell {

// uses-cert: stamp GOLD 405D-D5F4-3AD4-840E
RadioClock::RadioClock(const boot_shell::IEspClockApi& timer) noexcept
    : timer_(timer)
{
}

// uses-cert: stamp GOLD BAB3-E58E-6E55-A030
std::uint64_t RadioClock::nowMs() const
{
    return timer_.microsSinceBoot() / boot_shell::kMicrosPerMilli;
}

}  // namespace radio_shell
