// uses-cert: stamp-file GOLD 35A0-EE41-81D4-3B5B
/// @file
/// Check of the BQ25896 charger.
#pragma once

#include <cstdint>

#include "core/monotonic_clock.hpp"
#include "diag/reading_cell.hpp"
#include "power/bq25896.hpp"
#include "power/i_battery_fitment.hpp"
#include "power/power_observers.hpp"

namespace diag {

/// How the safe charge configuration of this start went.
enum class SafeConfig : std::uint8_t { NotTried, Applied, Failed };

/// Verdict of the charger. It passes only after a safe configuration in
/// this start and a last reading without a present fault. A failed
/// configuration stays for the whole start. Without a declared battery the
/// faults of the battery and of its thermistor do not fail it.
///
/// A charger that REG14 did not identify was never written, so it may
/// still be charging: the detail says so. A later read of REG14 that names
/// a BQ25896 does not clear it: the check stays Failed with that detail
/// until the next start, even if the charge has been turned off since.
///
/// An error NotPowered means the I2C bus was not opened. onSafeConfig()
/// runs in the start, before the task that calls onStatus() exists; read()
/// may run in any task. It writes to no chip.
// uses-cert: stamp GOLD 4BB1-D323-524D-2713
class ChargerCheck final : public IDiagCheck,
                           public power::IChargerObserver {
public:
    /// The declaration that counts in this start.
    // uses-cert: stamp GOLD 3027-AA9C-0779-64C7
    explicit ChargerCheck(power::BatteryFitted fitted) noexcept
        : fitted_(fitted)
    {
    }

    /// Records the outcome of the safe charge configuration and whether
    /// the charger was identified by its end.
    void onSafeConfig(
        const platform::PlatformResult<power::StartupReport>& report,
        power::ChargerIdentity identity, core::Instant<core::ms> at);

    /// Records one real reading of the charger.
    void onStatus(
        const platform::PlatformResult<power::ChargerStatus>& status,
        std::uint32_t nowMs) override;

    /// The cached verdict.
    [[nodiscard]] Reading read() const override;

private:
    power::BatteryFitted fitted_;
    SafeConfig safeConfig_ = SafeConfig::NotTried;
    ReadingCell cell_;
};

}  // namespace diag
