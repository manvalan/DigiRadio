// uses-cert: stamp-file GOLD A7F9-12CA-099C-25FD
/// @file
/// Reads and writes of the declaration: every session is closed on every
/// path.
#include "power_shell/nvs_battery_fitment.hpp"

#include "boot_shell/esp_constants.hpp"
#include "boot_shell/nvs_namespaces.hpp"

namespace power_shell {

namespace {

/// A namespace or key never written means the default, No.
// uses-cert: stamp GOLD 4CBE-4F3E-ED81-5BFC
std::expected<power::BatteryFitted, platform::PlatformError> noOrFailure(
    boot_shell::EspCode code) noexcept
{
    if (code == boot_shell::kEspErrNvsNotFound) {
        return power::BatteryFitted::No;
    }
    return std::unexpected(platform::PlatformError::Driver);
}

}  // namespace

// uses-cert: stamp GOLD 4A2A-9F97-5610-9801
platform::PlatformStatus NvsBatteryFitment::load()
{
    const auto stored = read();
    if (!stored) {
        return std::unexpected(stored.error());
    }
    cached_ = *stored;
    return {};
}

// uses-cert: stamp GOLD B6AB-15D6-2B18-582C
power::BatteryFitted NvsBatteryFitment::fitted() const
{
    return cached_;
}

// uses-cert: stamp GOLD 6E65-63C7-CD30-78F4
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
// uses-cert: stamp GOLD 0916-AE4E-5770-4402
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

// uses-cert: stamp GOLD A8B6-108C-E066-2B46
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
