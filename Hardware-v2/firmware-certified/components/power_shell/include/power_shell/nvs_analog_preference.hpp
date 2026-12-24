// uses-cert: stamp-file GOLD A863-B2EE-1E77-4455
/// @file
/// The automatic power-on preference, stored in NVS.
#pragma once

#include <cstdint>
#include <expected>

#include "boot_shell/esp_nvs_api.hpp"
#include "platform/explicit_command.hpp"
#include "platform/platform_error.hpp"
#include "power/i_analog_preference.hpp"
#include "power_shell/power_shell_constants.hpp"

namespace power_shell {

/// The preference a stored byte means: On for kStoredAutoOn only.
// uses-cert: stamp GOLD 6932-AE73-A89B-47B4
[[nodiscard]] constexpr power::AutoPreference preferenceOf(
    std::uint8_t stored) noexcept
{
    return stored == kStoredAutoOn ? power::AutoPreference::On
                                   : power::AutoPreference::Off;
}

/// The byte that stores the preference.
// uses-cert: stamp GOLD 6A3C-F8B0-332D-DF5B
[[nodiscard]] constexpr std::uint8_t storedValueOf(
    power::AutoPreference preference) noexcept
{
    return preference == power::AutoPreference::On ? kStoredAutoOn
                                                   : kStoredAutoOff;
}

/// Keeps the preference in the platform namespace. It reads the storage on
/// every query and writes it only in set(). NVS must be started before.
// uses-cert: stamp GOLD A2E4-404B-6E81-24DF
class NvsAnalogPreference final : public power::IAnalogPreference {
public:
    /// Works through the NVS seam, which outlives the store.
    // uses-cert: stamp GOLD 4FB1-0501-8DC7-06C5
    explicit NvsAnalogPreference(boot_shell::IEspNvsApi& nvs) noexcept
        : nvs_{nvs}
    {
    }

    /// The stored preference, or Off when read() fails.
    [[nodiscard]] power::AutoPreference current() const override;

    /// The stored preference, Off when none was stored yet, or Driver when
    /// the storage cannot be read.
    [[nodiscard]] std::expected<power::AutoPreference,
                                platform::PlatformError>
    read() const;

    /// Stores and commits the preference. Denied unless a person sends the
    /// command (On over HTTP only); Driver when the storage fails.
    [[nodiscard]] platform::PlatformStatus set(
        const platform::ExplicitCommand& command,
        power::AutoPreference preference) override;

private:
    /// Writes the byte through an open session and makes it durable.
    [[nodiscard]] platform::PlatformStatus storeIn(
        boot_shell::NvsSessionId session, std::uint8_t value);

    boot_shell::IEspNvsApi& nvs_;
};

}  // namespace power_shell
