// uses-cert: stamp-file GOLD 7526-746F-9117-304F
/// @file
/// Conversion of the timer reading into the uptime the boot path uses.

#include "boot_shell/clock_adapter.hpp"

#include "boot_shell/esp_constants.hpp"

namespace boot_shell {

/// The timer is read in microseconds; the boot path counts milliseconds.
// uses-cert: stamp GOLD 84B3-E51B-5671-128B
ClockAdapter::ClockAdapter(const IEspClockApi& timer) noexcept
    : timer_(timer)
{
}

/// Whole milliseconds since the boot. The sub-millisecond part is dropped,
/// so the uptime never runs ahead of the timer.
// uses-cert: stamp GOLD 024A-64D3-98D7-2A63
std::uint32_t ClockAdapter::nowMs() const
{
    return static_cast<std::uint32_t>(timer_.microsSinceBoot()
                                      / kMicrosPerMilli);
}

}  // namespace boot_shell
