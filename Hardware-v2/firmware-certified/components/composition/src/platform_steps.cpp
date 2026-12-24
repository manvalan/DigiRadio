// uses-cert: stamp-file GOLD AA6A-F0A2-13A2-8AC4
/// @file
/// The start steps of the platform: safe power, safe charge, identifier.

#include "composition/platform_steps.hpp"

#include <expected>
#include <optional>

namespace composition {

namespace {

/// The status of a result, without its value.
template <typename T>
// uses-cert: stamp GOLD 280C-89CB-9A76-BC8D
platform::PlatformStatus statusOf(const platform::PlatformResult<T>& result)
{
    if (result) {
        return {};
    }
    return std::unexpected(result.error());
}

/// The identifier as the health card holds it, empty after a failed read.
// uses-cert: stamp GOLD 74A3-D28A-6CF1-785F
std::optional<boot::Eui64> cardEui64(
    const platform::PlatformResult<storage::Eui64>& eui)
{
    if (!eui) {
        return std::nullopt;
    }
    return eui->bytes();
}

}  // namespace

// uses-cert: stamp GOLD 834E-33D6-A31D-52DC
PlatformSteps::PlatformSteps(const PlatformStepParts& parts) noexcept
    : parts_{parts},
      startup_{std::unexpected(platform::PlatformError::Driver)}
{
}

// uses-cert: stamp GOLD 739E-0957-6EFA-61FD
void PlatformSteps::run()
{
    startup_ = parts_.power.run();
    parts_.checks.charger.record(
        readingOf(statusOf(startup_), parts_.clock.now()));
    const auto eui = parts_.eeprom.readEui64();
    parts_.checks.eui64.record(readingOf(statusOf(eui), parts_.clock.now()));
    parts_.identity.recordEui64(cardEui64(eui));
}

const platform::PlatformResult<power::StartupReport>&
// uses-cert: stamp GOLD 3D80-CE90-327E-8D5B
PlatformSteps::startup() const noexcept
{
    return startup_;
}

}  // namespace composition
