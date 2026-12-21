// uses-cert: stamp-file GOLD 5CAE-0EC2-99F4-DD28
/// @file
/// Switching of the analog power domain.
#include "platform/power_rails.hpp"

#include "platform/board_constants.hpp"

namespace platform {

// uses-cert: stamp GOLD 5DEA-55B9-FD35-53C4
PlatformStatus PowerRails::forceOff()
{
    const PlatformStatus driven = enablePin_.setOutput(0);
    if (driven.has_value()) {
        onSinceMs_.reset();
    }
    return driven;
}

// uses-cert: stamp GOLD F8D6-B17B-2154-7601
PlatformStatus PowerRails::enableAnalog(
    const ExplicitCommand& /*proof*/, std::uint32_t nowMs)
{
    if (analogEnabled()) {
        return {};
    }
    const PlatformStatus driven = enablePin_.setOutput(1);
    if (driven.has_value()) {
        onSinceMs_ = nowMs;
    }
    return driven;
}

// uses-cert: stamp GOLD EEA8-2B87-35E4-6ED5
PlatformStatus PowerRails::disableAnalog()
{
    return forceOff();
}

// uses-cert: stamp GOLD E1B1-FE1F-8B71-A7EF
bool PowerRails::analogEnabled() const noexcept
{
    return onSinceMs_.has_value();
}

// uses-cert: stamp GOLD 6A54-E354-94DF-2628
bool PowerRails::settled(std::uint32_t nowMs) const noexcept
{
    // Unsigned subtraction gives the elapsed time across a clock wrap.
    return onSinceMs_.has_value() && nowMs - *onSinceMs_ >= kAnalogSettleMs;
}

}  // namespace platform
