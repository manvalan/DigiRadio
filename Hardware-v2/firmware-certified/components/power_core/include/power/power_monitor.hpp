// uses-cert: stamp-file GOLD BF3D-B07A-33DE-DCDE
/// @file
/// Periodic status of the charger, the gauge and the alert line.
#pragma once

#include <cstdint>
#include <optional>

#include "platform/platform_error.hpp"
#include "power/bq25896.hpp"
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
// uses-cert: stamp GOLD CFB6-470A-7BA9-9FA1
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
};

/// Keeps the last PowerStatus. The chips are read at most once per
/// kPowerPoll; the alert line is sampled on every poll, because its
/// debounce needs samples much closer than that.
// uses-cert: stamp GOLD 4C5A-4A11-85F2-63F1
class PowerMonitor {
public:
    /// Watches the three parts without reading them yet.
    // uses-cert: stamp GOLD 58BE-EE2A-14FE-9C67
    PowerMonitor(Bq25896& charger, Max17048& gauge,
                 PowerAlert& alert) noexcept
        : charger_{charger}, gauge_{gauge}, alert_{alert}
    {
    }

    /// Samples the alert and, when a period has passed, reads the charger
    /// and the gauge. Returns the outcome of the latest reading of the
    /// chips, the charger error before the gauge error. A gauge that is
    /// Absent is not an error.
    [[nodiscard]] platform::PlatformStatus poll(std::uint32_t nowMs);

    /// Status as the last poll left it.
    [[nodiscard]] const PowerStatus& last() const noexcept;

private:
    /// True before the first reading and once a period has passed.
    [[nodiscard]] bool due(std::uint32_t nowMs) const noexcept;

    /// Reads the charger, then the gauge, whatever the first one did.
    [[nodiscard]] platform::PlatformStatus readChips();

    /// Stores the health of the charger.
    [[nodiscard]] platform::PlatformStatus readCharger();

    /// Stores the health and the level of the gauge.
    [[nodiscard]] platform::PlatformStatus readGauge();

    Bq25896& charger_;
    Max17048& gauge_;
    PowerAlert& alert_;
    PowerStatus status_;
    /// Clock reading of the latest reading of the chips.
    std::optional<std::uint32_t> readAtMs_;
    /// Outcome of that reading.
    platform::PlatformStatus outcome_;
};

}  // namespace power
