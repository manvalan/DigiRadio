// uses-cert: stamp-file GOLD 82B3-6DE7-E7C5-2D46
/// @file
/// Switching of the analog power domain.
#include "platform/power_rails.hpp"

#include "platform/board_constants.hpp"

namespace platform {

// uses-cert: stamp GOLD 98B4-F06F-3FAD-050D
PlatformStatus PowerRails::forceOff()
{
    const PlatformStatus driven = enablePin_.setOutput(core::PinLevel::Low);
    if (driven.has_value()) {
        on_.store(false, std::memory_order_release);
    }
    return driven;
}

// uses-cert: stamp GOLD 8388-CE67-6B14-08EC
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

// uses-cert: stamp GOLD 926E-9DE7-B65D-F1B9
bool PowerRails::analogEnabled() const noexcept
{
    return on_.load(std::memory_order_acquire);
}

// uses-cert: stamp GOLD CB53-D3FD-1528-D810
bool PowerRails::settled(core::Instant<core::ms> now) const noexcept
{
    return analogEnabled()
        && now - onSince_.load(std::memory_order_acquire) >= kAnalogSettle;
}

}  // namespace platform
