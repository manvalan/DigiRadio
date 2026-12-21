// uses-cert: stamp-file GOLD CA72-CFCA-4D0D-229B
/// @file
/// Power rules of an OTA.
#include "power/ota_power_guard.hpp"

#include <utility>

namespace power {

// uses-cert: stamp GOLD 1A2D-FFA4-816E-B3CA
platform::PlatformStatus OtaPowerGuard::begin(
    std::optional<platform::ExplicitCommand> analogCommand)
{
    if (active_) {
        return std::unexpected(platform::PlatformError::BadArgument);
    }
    active_ = true;
    if (parts_.rails.analogEnabled()) {
        restore_ = analogCommand;
    }
    const platform::PlatformStatus radio = parts_.radio.setReducedTx();
    const platform::PlatformStatus off = parts_.gate.shutDown();
    return radio.has_value() ? off : radio;
}

// uses-cert: stamp GOLD 8CE1-5948-B62E-8768
void OtaPowerGuard::succeeded() noexcept
{
    active_ = false;
    restore_.reset();
}

// uses-cert: stamp GOLD 6BAD-BA08-05BF-7E52
platform::PlatformStatus OtaPowerGuard::failed(std::uint32_t nowMs)
{
    if (!active_) {
        return std::unexpected(platform::PlatformError::BadArgument);
    }
    active_ = false;
    const platform::PlatformStatus radio = parts_.radio.setNormalTx();
    const platform::PlatformStatus analog = restoreAnalog(nowMs);
    return radio.has_value() ? analog : radio;
}

// uses-cert: stamp GOLD C25A-A8C8-46E8-2D40
platform::PlatformStatus OtaPowerGuard::restoreAnalog(std::uint32_t nowMs)
{
    const auto command = std::exchange(restore_, std::nullopt);
    if (!command.has_value()) {
        return {};
    }
    return parts_.rails.enableAnalog(*command, nowMs);
}

}  // namespace power
