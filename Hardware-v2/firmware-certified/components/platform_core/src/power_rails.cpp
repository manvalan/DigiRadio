// uses-cert: stamp-file GOLD 5CAE-0EC2-99F4-DD28
/// @file
/// Switching of the analog power domain.
#include "platform/power_rails.hpp"

#include "platform/board_constants.hpp"

namespace platform {

// uses-cert: stamp GOLD E4FD-2D3D-4304-CD81
PlatformStatus PowerRails::forceOff()
{
    const PlatformStatus driven = enablePin_.setOutput(0);
    if (driven.has_value()) {
        onSinceMs_.reset();
    }
    return driven;
}

// uses-cert: stamp GOLD 793F-ED97-B845-BFA8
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

// uses-cert: stamp GOLD 9F78-F66B-299F-2C59
PlatformStatus PowerRails::disableAnalog()
{
    return forceOff();
}

// uses-cert: stamp GOLD 22A9-B306-247E-4576
bool PowerRails::analogEnabled() const noexcept
{
    return onSinceMs_.has_value();
}

// uses-cert: stamp GOLD 1391-36DE-9E1D-3245
bool PowerRails::settled(std::uint32_t nowMs) const noexcept
{
    // Unsigned subtraction gives the elapsed time across a clock wrap.
    return onSinceMs_.has_value() && nowMs - *onSinceMs_ >= kAnalogSettleMs;
}

}  // namespace platform
