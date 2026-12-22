// uses-cert: stamp-file GOLD 1924-E276-EE2B-1A12
/// @file
/// Switching of the analog power domain.
#include "platform/power_rails.hpp"

#include "platform/board_constants.hpp"

namespace platform {

// uses-cert: stamp GOLD 782E-B6D1-F1C1-DF63
PlatformStatus PowerRails::forceOff()
{
    const PlatformStatus driven = enablePin_.setOutput(core::PinLevel::Low);
    if (driven.has_value()) {
        on_.store(false, std::memory_order_release);
    }
    return driven;
}

// uses-cert: stamp GOLD BA15-5DF2-DB64-6541
PlatformStatus PowerRails::enableAnalog(
    const ExplicitCommand& /*proof*/, core::Instant<core::ms> now)
{
    if (analogEnabled()) {
        return {};
    }
    const PlatformStatus driven = enablePin_.setOutput(core::PinLevel::High);
    if (driven.has_value()) {
        onSince_.store(now, std::memory_order_release);
        on_.store(true, std::memory_order_release);
    }
    return driven;
}

// uses-cert: stamp GOLD ABDC-B514-405E-5689
bool PowerRails::analogEnabled() const noexcept
{
    return on_.load(std::memory_order_acquire);
}

// uses-cert: stamp GOLD A458-3F2A-97FA-6F2C
bool PowerRails::settled(core::Instant<core::ms> now) const noexcept
{
    return analogEnabled()
        && now - onSince_.load(std::memory_order_acquire) >= kAnalogSettle;
}

}  // namespace platform
