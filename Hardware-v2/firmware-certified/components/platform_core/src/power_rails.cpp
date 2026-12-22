// uses-cert: stamp-file GOLD 5AF7-32C3-1B2D-F8F7
/// @file
/// Switching of the analog power domain.
#include "platform/power_rails.hpp"

#include "platform/board_constants.hpp"

namespace platform {

namespace {

/// True for the epochs during which the domain is on.
// uses-cert: stamp GOLD 8AA5-E78B-A952-B7DD
bool isOnEpoch(std::uint32_t epoch) noexcept
{
    return epoch % 2 != 0;
}

}  // namespace

// uses-cert: stamp GOLD 2DB4-59D8-C5A7-76CD
PlatformStatus PowerRails::forceOff()
{
    const PlatformStatus driven = enablePin_.setOutput(0);
    if (driven.has_value() && analogEnabled()) {
        epoch_.fetch_add(1, std::memory_order_release);
    }
    return driven;
}

// uses-cert: stamp GOLD 4AF1-571C-3768-872A
PlatformStatus PowerRails::enableAnalog(
    const ExplicitCommand& /*proof*/, std::uint32_t nowMs)
{
    if (analogEnabled()) {
        return {};
    }
    const PlatformStatus driven = enablePin_.setOutput(1);
    if (driven.has_value()) {
        onSinceMs_.store(nowMs, std::memory_order_release);
        epoch_.fetch_add(1, std::memory_order_release);
    }
    return driven;
}

// uses-cert: stamp GOLD FEE4-33CB-72C2-99BE
PlatformStatus PowerRails::disableAnalog()
{
    return forceOff();
}

// uses-cert: stamp GOLD 7302-AAAA-7E81-6DB4
bool PowerRails::analogEnabled() const noexcept
{
    return isOnEpoch(epoch_.load(std::memory_order_acquire));
}

// uses-cert: stamp GOLD 34C1-EB1D-5E83-1374
bool PowerRails::settled(std::uint32_t nowMs) const noexcept
{
    const std::uint32_t epoch = epoch_.load(std::memory_order_acquire);
    if (!isOnEpoch(epoch)) {
        return false;
    }
    if (settledEpoch_.load(std::memory_order_acquire) == epoch) {
        return true;
    }
    // Unsigned subtraction gives the elapsed time across a clock wrap.
    const std::uint32_t elapsed =
        nowMs - onSinceMs_.load(std::memory_order_acquire);
    const bool done =
        elapsed >= kAnalogSettleMs && elapsed < kAnalogBeforePowerOnMs;
    if (done) {
        settledEpoch_.store(epoch, std::memory_order_release);
    }
    return done;
}

}  // namespace platform
