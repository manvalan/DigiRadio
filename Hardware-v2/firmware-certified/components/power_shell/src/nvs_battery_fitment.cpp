// uses-cert: stamp-file GOLD 1C5B-88E9-3AF7-7286
/// @file
/// Reads and writes of the declaration: every session is closed on every
/// path.
#include "power_shell/nvs_battery_fitment.hpp"

#include "boot_shell/esp_constants.hpp"
#include "boot_shell/nvs_namespaces.hpp"

namespace power_shell {

namespace {

/// A namespace or key never written means the default, No.
// uses-cert: stamp GOLD A2C0-6260-6599-CF3B
std::expected<power::BatteryFitted, platform::PlatformError> noOrFailure(
    boot_shell::EspCode code) noexcept
{
    if (code == boot_shell::kEspErrNvsNotFound) {
        return power::BatteryFitted::No;
    }
    return std::unexpected(platform::PlatformError::Driver);
}

}  // namespace

// uses-cert: stamp GOLD A483-EC50-6ED3-35E2
platform::PlatformStatus NvsBatteryFitment::load()
{
    const auto stored = read();
    if (!stored) {
        return std::unexpected(stored.error());
    }
    cached_ = *stored;
    return {};
}

// uses-cert: stamp GOLD DA64-FD3E-FC1C-D030
power::BatteryFitted NvsBatteryFitment::fitted() const
{
    return cached_;
}

// uses-cert: stamp GOLD DD76-B298-C2F7-7DE0
platform::PlatformStatus NvsBatteryFitment::set(
    const platform::ExplicitCommand& command, power::BatteryFitted fitted)
{
    if (command.source() != platform::CommandSource::Http) {
        return std::unexpected(platform::PlatformError::Denied);
    }
    const auto session = nvs_.open(boot_shell::kPlatformNamespace,
                                   boot_shell::NvsAccess::ReadWrite);
    if (!session) {
        return std::unexpected(platform::PlatformError::Driver);
    }
    const auto result = storeIn(*session, storedValueOf(fitted));
    nvs_.close(*session);
    if (result.has_value()) {
        cached_ = fitted;
    }
    return result;
}

std::expected<power::BatteryFitted, platform::PlatformError>
// uses-cert: stamp GOLD BFB0-426D-FB41-8DCE
NvsBatteryFitment::read() const
{
    const auto session = nvs_.open(boot_shell::kPlatformNamespace,
                                   boot_shell::NvsAccess::ReadOnly);
    if (!session) {
        return noOrFailure(session.error());
    }
    const auto stored = nvs_.getU8(*session, kBatteryFittedKey);
    nvs_.close(*session);
    if (!stored) {
        return noOrFailure(stored.error());
    }
    return fitmentOf(*stored);
}

// uses-cert: stamp GOLD EA43-83BE-63D6-7E37
platform::PlatformStatus NvsBatteryFitment::storeIn(
    boot_shell::NvsSessionId session, std::uint8_t value)
{
    if (!nvs_.setU8(session, kBatteryFittedKey, value)
        || !nvs_.commit(session)) {
        return std::unexpected(platform::PlatformError::Driver);
    }
    return {};
}

}  // namespace power_shell
