// uses-cert: stamp-file GOLD 0D0D-7BC0-32C7-1DF0
/// @file
/// Time limit of one boot.

#include "radio/boot_deadline.hpp"

#include "radio/transport_constants.hpp"

namespace radio {

// uses-cert: stamp GOLD 0BFB-0A17-C8D3-D614
BootDeadline::BootDeadline(const IClockMs& clock) noexcept
    : clock_(clock), startMs_(clock.nowMs())
{
}

// uses-cert: stamp GOLD 3F91-72D1-F543-C99A
std::uint64_t BootDeadline::elapsedMs() const
{
    return clock_.nowMs() - startMs_;
}

// uses-cert: stamp GOLD E2AD-264F-7360-45EC
RadioStatus BootDeadline::inTime() const
{
    if (elapsedMs() > kBootTimeoutMs) {
        return std::unexpected(RadioError::Timeout);
    }
    return {};
}

}  // namespace radio
