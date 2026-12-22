// uses-cert: stamp-file GOLD 776F-663E-0841-2991
/// @file
/// Periodic status of the charger, the gauge and the alert line.
#pragma once

#include <cstdint>
#include <optional>

#include "platform/platform_error.hpp"
#include "power/bq25896.hpp"
#include "power/charge_keeper.hpp"
#include "power/max17048.hpp"
#include "power/power_alert.hpp"

namespace power {

/// What is known of the charger.
enum class ChargerHealth : std::uint8_t {
    /// Its status was read and holds no present fault; a fault that was
    /// only latched does not count.
    Ok,
    /// Its status was read and holds a present fault.
    Fault,
    /// It was not read.
    Unknown,
};

/// State of the power parts at the last poll. Before the first one,
/// everything is Unknown.
// uses-cert: stamp GOLD 8B6C-3D82-9826-ACDA
struct PowerStatus {
    /// Health of the charger.
    ChargerHealth charger{ChargerHealth::Unknown};
    /// What is known of the gauge.
    GaugePresence gauge{GaugePresence::Unknown};
    /// Battery level; only a Present gauge gives one.
    std::optional<BatteryLevel> level{};
    /// State of PWR_ALERT.
    AlertState alert{AlertState::Unknown};
    /// Latched and present faults of the charger; none while it is
    /// Unknown.
    std::optional<FaultReading> chargerFaults{};
    /// Declared battery, as the charger follows it.
    BatteryFitted battery{BatteryFitted::No};
};

/// Keeps the last PowerStatus. The chips are read at most once per
/// kPowerPoll; the alert line is sampled on every poll, because its
/// debounce needs samples much closer than that.
// uses-cert: stamp GOLD 222B-3D86-AFC5-1CED
class PowerMonitor {
public:
    /// Watches the three parts and drives the charge without reading them
    /// yet.
    // uses-cert: stamp GOLD 810C-46BD-F16A-E5FC
    PowerMonitor(Bq25896& charger, Max17048& gauge, PowerAlert& alert,
                 ChargeKeeper& keeper) noexcept
        : charger_{charger}, gauge_{gauge}, alert_{alert}, keeper_{keeper}
    {
    }

    /// Samples the alert and, when a period has passed, sets the charge
    /// as declared and reads the charger and the gauge. Returns the outcome
    /// of that latest round: the charge error before the charger error,
    /// then the gauge error. A gauge that is Absent is not an error.
    [[nodiscard]] platform::PlatformStatus poll(std::uint32_t nowMs);

    /// Status as the last poll left it.
    [[nodiscard]] const PowerStatus& last() const noexcept;

private:
    /// True before the first reading and once a period has passed.
    [[nodiscard]] bool due(std::uint32_t nowMs) const noexcept;

    /// Sets the charge, then reads the charger and the gauge, whatever the
    /// steps before did.
    [[nodiscard]] platform::PlatformStatus readChips();

    /// Stores the health of the charger.
    [[nodiscard]] platform::PlatformStatus readCharger();

    /// Stores the health and the level of the gauge.
    [[nodiscard]] platform::PlatformStatus readGauge();

    Bq25896& charger_;
    Max17048& gauge_;
    PowerAlert& alert_;
    ChargeKeeper& keeper_;
    PowerStatus status_;
    /// Clock reading of the latest reading of the chips.
    std::optional<std::uint32_t> readAtMs_;
    /// Outcome of that reading.
    platform::PlatformStatus outcome_;
};

}  // namespace power
