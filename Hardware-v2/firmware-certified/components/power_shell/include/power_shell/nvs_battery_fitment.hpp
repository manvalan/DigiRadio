// uses-cert: stamp-file GOLD 3DF1-F1C9-1499-F710
/// @file
/// The declared battery, stored in NVS.
#pragma once

#include <atomic>
#include <cstdint>
#include <expected>

#include "boot_shell/esp_nvs_api.hpp"
#include "platform/explicit_command.hpp"
#include "platform/platform_error.hpp"
#include "power/i_battery_fitment.hpp"
#include "power_shell/power_shell_constants.hpp"

namespace power_shell {

/// The declaration a stored byte means: Yes for kStoredBatteryFitted only.
// uses-cert: stamp GOLD 2265-3FAE-E079-5E3C
[[nodiscard]] constexpr power::BatteryFitted fitmentOf(
    std::uint8_t stored) noexcept
{
    return stored == kStoredBatteryFitted ? power::BatteryFitted::Yes
                                          : power::BatteryFitted::No;
}

/// The byte that stores the declaration.
// uses-cert: stamp GOLD 11B7-4637-0D16-DE7F
[[nodiscard]] constexpr std::uint8_t storedValueOf(
    power::BatteryFitted fitted) noexcept
{
    return fitted == power::BatteryFitted::Yes ? kStoredBatteryFitted
                                               : kStoredNoBattery;
}

/// Keeps the declaration in the platform namespace. load() reads it once at
/// start-up, after NVS; queries answer from memory, so any task may ask.
// uses-cert: stamp GOLD 7CE1-33BB-ECF1-A4F0
class NvsBatteryFitment final : public power::IBatteryFitment {
public:
    /// Works through the NVS seam, which outlives the store.
    // uses-cert: stamp GOLD 5FDC-B6E0-05C4-D160
    explicit NvsBatteryFitment(boot_shell::IEspNvsApi& nvs) noexcept
        : nvs_{nvs}
    {
    }

    /// Takes the stored declaration. Nothing stored is No and succeeds;
    /// Driver when the storage cannot be read, and the answer stays No.
    [[nodiscard]] platform::PlatformStatus load();

    /// The declaration loaded or last stored; No before both.
    [[nodiscard]] power::BatteryFitted fitted() const override;

    /// Stores and commits the declaration, then answers it. Denied unless
    /// the command comes over HTTP; Driver when the storage fails.
    [[nodiscard]] platform::PlatformStatus set(
        const platform::ExplicitCommand& command,
        power::BatteryFitted fitted) override;

private:
    /// The stored declaration, No when none was stored yet.
    [[nodiscard]] std::expected<power::BatteryFitted,
                                platform::PlatformError>
    read() const;

    /// Writes the byte through an open session and makes it durable.
    [[nodiscard]] platform::PlatformStatus storeIn(
        boot_shell::NvsSessionId session, std::uint8_t value);

    boot_shell::IEspNvsApi& nvs_;
    std::atomic<power::BatteryFitted> cached_{power::BatteryFitted::No};
};

}  // namespace power_shell
