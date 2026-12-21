// uses-cert: stamp-file GOLD 5CAE-0EC2-99F4-DD28
/// @file
/// Switching of the analog power domain.
#include "platform/power_rails.hpp"

#include "platform/board_constants.hpp"

namespace platform {

// uses-cert: stamp GOLD 42C3-0AE8-F3FC-0F47
PlatformStatus PowerRails::forceOff()
{
    const PlatformStatus driven = enablePin_.setOutput(0);
    if (driven.has_value()) {
        onSinceMs_.reset();
    }
    return driven;
}

// uses-cert: stamp GOLD 57B0-9D7A-DBBB-253C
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

// uses-cert: stamp GOLD D6DD-ACD1-B48B-F3EA
PlatformStatus PowerRails::disableAnalog()
{
    return forceOff();
}

// uses-cert: stamp GOLD 0AF4-1B37-1C31-305B
bool PowerRails::analogEnabled() const noexcept
{
    return onSinceMs_.has_value();
}

// uses-cert: stamp GOLD DBA2-909F-4690-93B8
bool PowerRails::settled(std::uint32_t nowMs) const noexcept
{
    // Unsigned subtraction gives the elapsed time across a clock wrap.
    return onSinceMs_.has_value() && nowMs - *onSinceMs_ >= kAnalogSettleMs;
}

}  // namespace platform
