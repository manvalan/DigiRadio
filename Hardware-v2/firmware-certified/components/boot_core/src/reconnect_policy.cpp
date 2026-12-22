// uses-cert: stamp-file GOLD 86FC-DFA7-7D26-392E
/// @file
/// Growth of the wait between Wi-Fi reconnection attempts.

#include "boot/reconnect_policy.hpp"

#include <algorithm>

#include "boot/wifi_constants.hpp"

namespace boot {

namespace {

/// Wait that follows the given one after a failed attempt, capped.
// uses-cert: stamp GOLD 2696-E251-56D7-D134
core::Delay<core::ms> grownDelay(core::Delay<core::ms> delay) noexcept
{
    return std::min(delay * kReconnectGrowthFactor, kReconnectMaxDelay);
}

}  // namespace

// uses-cert: stamp GOLD 3F6C-E8DF-F89D-D0A1
ReconnectPolicy::ReconnectPolicy() noexcept : delay_(kReconnectBaseDelay)
{
}

// uses-cert: stamp GOLD A726-BA40-E7D0-18A5
core::Delay<core::ms> ReconnectPolicy::nextDelay() const noexcept
{
    return delay_;
}

// uses-cert: stamp GOLD 83B5-2FE4-1B0F-07DE
void ReconnectPolicy::recordFailure() noexcept
{
    delay_ = grownDelay(delay_);
}

// uses-cert: stamp GOLD E2AA-CEA7-FF81-033A
void ReconnectPolicy::recordSuccess() noexcept
{
    delay_ = kReconnectBaseDelay;
}

}  // namespace boot
