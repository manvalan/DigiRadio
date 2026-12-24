// uses-cert: stamp-file GOLD 562F-0E89-5061-7AFC
/// @file
/// The start steps of the platform: safe power, safe charge, identifier.

#include "composition/platform_steps.hpp"

#include <expected>
#include <optional>

namespace composition {

namespace {

/// The status of a result, without its value.
template <typename T>
// uses-cert: stamp GOLD A5B1-5957-79FB-4F29
platform::PlatformStatus statusOf(const platform::PlatformResult<T>& result)
{
    if (result) {
        return {};
    }
    return std::unexpected(result.error());
}

/// The identifier as the health card holds it, empty after a failed read.
// uses-cert: stamp GOLD 5E9D-B737-B5BA-D968
std::optional<boot::Eui64> cardEui64(
    const platform::PlatformResult<storage::Eui64>& eui)
{
    if (!eui) {
        return std::nullopt;
    }
    return eui->bytes();
}

}  // namespace

// uses-cert: stamp GOLD F172-EC54-D021-6F6C
PlatformSteps::PlatformSteps(const PlatformStepParts& parts) noexcept
    : parts_{parts},
      startup_{std::unexpected(platform::PlatformError::Driver)}
{
}

// uses-cert: stamp GOLD 79E4-8D65-2E7E-8E14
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
// uses-cert: stamp GOLD F8DF-B4ED-DD49-F954
PlatformSteps::startup() const noexcept
{
    return startup_;
}

}  // namespace composition
