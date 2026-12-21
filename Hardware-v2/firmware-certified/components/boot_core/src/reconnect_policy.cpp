// uses-cert: stamp-file GOLD 5265-1A39-ECED-FE94
/// @file
/// Growth of the wait between Wi-Fi reconnection attempts.

#include "boot/reconnect_policy.hpp"

#include <algorithm>

#include "boot/wifi_constants.hpp"

namespace boot {

namespace {

/// Wait that follows the given one after a failed attempt, capped.
// uses-cert: stamp GOLD 0CF5-DEA6-FE56-3D1D
std::uint32_t grownDelay(std::uint32_t delayMs) noexcept
{
    return std::min(delayMs * kReconnectGrowthFactor, kReconnectMaxDelayMs);
}

}  // namespace

// uses-cert: stamp GOLD 0460-A85C-8A6A-1C3C
ReconnectPolicy::ReconnectPolicy() noexcept : delayMs_(kReconnectBaseDelayMs)
{
}

// uses-cert: stamp GOLD FE00-3EAA-1931-4AB0
std::uint32_t ReconnectPolicy::nextDelayMs() const noexcept
{
    return delayMs_;
}

// uses-cert: stamp GOLD C84D-C121-DAA4-371D
void ReconnectPolicy::recordFailure() noexcept
{
    delayMs_ = grownDelay(delayMs_);
}

// uses-cert: stamp GOLD D354-B30D-671E-F8F2
void ReconnectPolicy::recordSuccess() noexcept
{
    delayMs_ = kReconnectBaseDelayMs;
}

}  // namespace boot
