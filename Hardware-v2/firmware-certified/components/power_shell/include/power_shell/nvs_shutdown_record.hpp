// uses-cert: stamp-file GOLD FA60-DC4D-1B5F-C6A4
/// @file
/// The cause of the last shutdown, kept in NVS across the ship mode.
#pragma once

#include <atomic>
#include <cstdint>
#include <expected>

#include "boot_shell/esp_nvs_api.hpp"
#include "platform/platform_error.hpp"
#include "power/shutdown_record.hpp"
#include "power_shell/power_shell_constants.hpp"

namespace power_shell {

/// The cause a stored byte means; an unknown byte is None.
// uses-cert: stamp GOLD CE1F-83DC-4657-C006
[[nodiscard]] constexpr power::ShutdownCause causeOf(
    std::uint8_t stored) noexcept
{
    if (stored == kStoredBatteryShutdown) {
        return power::ShutdownCause::BatteryCritical;
    }
    return stored == kStoredStorageShutdown ? power::ShutdownCause::Storage
                                            : power::ShutdownCause::None;
}

/// The byte that stores the cause.
// uses-cert: stamp GOLD 1D66-6D54-D31A-4F28
[[nodiscard]] constexpr std::uint8_t storedValueOf(
    power::ShutdownCause cause) noexcept
{
    if (cause == power::ShutdownCause::BatteryCritical) {
        return kStoredBatteryShutdown;
    }
    return cause == power::ShutdownCause::Storage ? kStoredStorageShutdown
                                                  : kStoredNoShutdown;
}

/// Keeps the cause in the platform namespace. load() takes it once at the
/// start and clears it, so it is told for one start only; last() answers
/// from memory, so any task may ask.
// uses-cert: stamp GOLD 3F8E-6E00-50D8-B48A
class NvsShutdownRecord final : public power::IShutdownRecord {
public:
    /// Works through the NVS seam, which outlives the record.
    // uses-cert: stamp GOLD 4353-F78C-EC8E-5E65
    explicit NvsShutdownRecord(boot_shell::IEspNvsApi& nvs) noexcept
        : nvs_{nvs}
    {
    }

    /// Takes the stored cause and clears it. Nothing stored is None and
    /// succeeds; Driver when the storage fails, and the answer stays None.
    [[nodiscard]] platform::PlatformStatus load();

    /// Stores and commits the cause; Driver when the storage fails.
    [[nodiscard]] platform::PlatformStatus record(
        power::ShutdownCause cause) override;

    /// The cause load() found; None before it.
    [[nodiscard]] power::ShutdownCause last() const override;

private:
    /// The stored cause, None when none was stored.
    [[nodiscard]] std::expected<power::ShutdownCause,
                                platform::PlatformError>
    read() const;

    boot_shell::IEspNvsApi& nvs_;
    std::atomic<power::ShutdownCause> found_{power::ShutdownCause::None};
};

}  // namespace power_shell
