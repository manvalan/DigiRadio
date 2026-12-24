// uses-cert: stamp-file GOLD 34B3-F3E0-3321-8C23
/// @file
/// Growth of the wait between Wi-Fi reconnection attempts.

#include "boot/reconnect_policy.hpp"

#include <algorithm>

#include "boot/wifi_constants.hpp"

namespace boot {

namespace {

/// Wait that follows the given one after a failed attempt, capped.
// uses-cert: stamp GOLD 2C2A-68BF-F69D-C33A
core::Delay<core::ms> grownDelay(core::Delay<core::ms> delay) noexcept
{
    return std::min(delay * kReconnectGrowthFactor, kReconnectMaxDelay);
}

}  // namespace

// uses-cert: stamp GOLD 0179-158E-6EED-10A1
ReconnectPolicy::ReconnectPolicy() noexcept : delay_(kReconnectBaseDelay)
{
}

// uses-cert: stamp GOLD 4C70-EFF4-665E-20E1
core::Delay<core::ms> ReconnectPolicy::nextDelay() const noexcept
{
    return delay_;
}

// uses-cert: stamp GOLD 4353-92CE-F4CF-4591
void ReconnectPolicy::recordFailure() noexcept
{
    delay_ = grownDelay(delay_);
}

// uses-cert: stamp GOLD F196-2ACD-2135-AD23
void ReconnectPolicy::recordSuccess() noexcept
{
    delay_ = kReconnectBaseDelay;
}

}  // namespace boot
