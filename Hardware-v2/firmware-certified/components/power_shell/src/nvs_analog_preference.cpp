// uses-cert: stamp-file GOLD 71AA-6517-C591-CF40
/// @file
/// Reads and writes of the preference: every session is closed on every path.
#include "power_shell/nvs_analog_preference.hpp"

#include "boot_shell/esp_constants.hpp"
#include "boot_shell/nvs_namespaces.hpp"

namespace power_shell {

namespace {

/// A namespace or key never written means the default, Off.
// uses-cert: stamp GOLD 964B-D95A-97D2-4E5D
std::expected<power::AutoPreference, platform::PlatformError> offOrFailure(
    boot_shell::EspCode code) noexcept
{
    if (code == boot_shell::kEspErrNvsNotFound) {
        return power::AutoPreference::Off;
    }
    return std::unexpected(platform::PlatformError::Driver);
}

/// Only a person changes the preference, and only HTTP turns it on.
// uses-cert: stamp GOLD 7B5C-5A0B-EC8F-9D0D
bool mayChange(platform::CommandSource source,
               power::AutoPreference preference) noexcept
{
    return source == platform::CommandSource::Http
        || (platform::isPersonCommand(source)
            && preference == power::AutoPreference::Off);
}

}  // namespace

// uses-cert: stamp GOLD F7EC-9835-5A68-9D9F
power::AutoPreference NvsAnalogPreference::current() const
{
    return read().value_or(power::AutoPreference::Off);
}

std::expected<power::AutoPreference, platform::PlatformError>
// uses-cert: stamp GOLD C918-B28E-F3B1-C5F3
NvsAnalogPreference::read() const
{
    const auto session = nvs_.open(boot_shell::kPlatformNamespace,
                                   boot_shell::NvsAccess::ReadOnly);
    if (!session) {
        return offOrFailure(session.error());
    }
    const auto stored = nvs_.getU8(*session, kAnalogAutoKey);
    nvs_.close(*session);
    if (!stored) {
        return offOrFailure(stored.error());
    }
    return preferenceOf(*stored);
}

// uses-cert: stamp GOLD D0B6-2C8A-1320-CA1A
platform::PlatformStatus NvsAnalogPreference::set(
    const platform::ExplicitCommand& command,
    power::AutoPreference preference)
{
    if (!mayChange(command.source(), preference)) {
        return std::unexpected(platform::PlatformError::Denied);
    }
    const auto session = nvs_.open(boot_shell::kPlatformNamespace,
                                   boot_shell::NvsAccess::ReadWrite);
    if (!session) {
        return std::unexpected(platform::PlatformError::Driver);
    }
    const auto result = storeIn(*session, storedValueOf(preference));
    nvs_.close(*session);
    return result;
}

// uses-cert: stamp GOLD 6CD4-D53F-DDB7-9D13
platform::PlatformStatus NvsAnalogPreference::storeIn(
    boot_shell::NvsSessionId session, std::uint8_t value)
{
    if (!nvs_.setU8(session, kAnalogAutoKey, value)
        || !nvs_.commit(session)) {
        return std::unexpected(platform::PlatformError::Driver);
    }
    return {};
}

}  // namespace power_shell
