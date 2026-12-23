// uses-cert: stamp-file GOLD 6E3E-01D4-CD7B-E3BB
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
#include "power/power_observers.hpp"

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
// uses-cert: stamp GOLD 9C64-7825-23B2-04B6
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
    /// Input source the charger declares; Unknown when it was not read.
    InputSource source{InputSource::Unknown};
};

/// Keeps the last PowerStatus. The chips are read at most once per
/// kPowerPoll; the alert line is sampled on every poll, because its
/// debounce needs samples much closer than that.
// uses-cert: stamp GOLD E09F-AD70-629A-DE51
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

    /// Sets who is told about each real reading of the chips, never about
    /// the kept status. Call it before the task that polls starts.
    void observe(const PowerObservers& observers) noexcept;

    /// Samples the alert and, when a period has passed, reads the charger,
    /// sets the charge as its faults and the declaration allow, and reads
    /// the gauge. Returns the outcome
    /// of that latest round: the charge error before the charger error,
    /// then the gauge error. A gauge that is Absent is not an error.
    [[nodiscard]] platform::PlatformStatus poll(std::uint32_t nowMs);

    /// Status as the last poll left it.
    [[nodiscard]] const PowerStatus& last() const noexcept;

private:
    /// When the chips were read last and what that gave.
    // uses-cert: stamp GOLD 7428-6A45-F977-7662
    struct Round {
        /// Clock reading; empty before the first one.
        std::optional<std::uint32_t> atMs;
        /// Outcome of that reading.
        platform::PlatformStatus outcome;
    };

    /// True before the first reading and once a period has passed.
    [[nodiscard]] bool due(std::uint32_t nowMs) const noexcept;

    /// Reads the charger, sets the charge, then reads the gauge, whatever
    /// the steps before did.
    [[nodiscard]] platform::PlatformStatus readChips(std::uint32_t nowMs);

    /// Reads the charger, then sets the charge as the reading allows and
    /// stores its health. The charge error comes before the read error.
    [[nodiscard]] platform::PlatformStatus chargeRound(std::uint32_t nowMs);

    /// Tells the observer and stores the health of the charger.
    [[nodiscard]] platform::PlatformStatus storeCharger(
        const platform::PlatformResult<ChargerStatus>& report,
        std::uint32_t nowMs);

    /// Stores the health and the level of the gauge.
    [[nodiscard]] platform::PlatformStatus readGauge(std::uint32_t nowMs);

    Bq25896& charger_;
    Max17048& gauge_;
    PowerAlert& alert_;
    ChargeKeeper& keeper_;
    PowerStatus status_;
    /// The latest reading of the chips.
    Round round_;
    PowerObservers observers_;
};

}  // namespace power
