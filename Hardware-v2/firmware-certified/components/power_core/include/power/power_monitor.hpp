// uses-cert: stamp-file GOLD E600-F00D-00EB-FFB7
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
#include "power/power_status.hpp"

namespace power {

/// Keeps the last PowerStatus. The chips are read at most once per
/// kPowerPoll; the alert line is sampled on every poll, because its
/// debounce needs samples much closer than that.
// uses-cert: stamp GOLD C71D-7ACC-AB1B-FCBF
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

    /// Samples the alert and, when a period has passed, sets the charge
    /// as declared and reads the charger and the gauge. Returns the outcome
    /// of that latest round: the charge error before the charger error,
    /// then the gauge error. A gauge that is Absent is not an error.
    [[nodiscard]] platform::PlatformStatus poll(std::uint32_t nowMs);

    /// Status as the last poll left it.
    [[nodiscard]] const PowerStatus& last() const noexcept;

private:
    /// Whether a conversion was started by the round before.
    enum class Conversion : std::uint8_t {
        /// None was: the result registers are not read.
        None,
        /// One was: its results are read next.
        Started,
    };

    /// When the chips were read last and what that gave.
    // uses-cert: stamp GOLD 8420-2601-562D-A9F0
    struct Round {
        /// Clock reading; empty before the first one.
        std::optional<std::uint32_t> atMs;
        /// Outcome of that reading.
        platform::PlatformStatus outcome;
        /// The ADC conversion it left running.
        Conversion conversion{Conversion::None};
    };

    /// True before the first reading and once a period has passed.
    [[nodiscard]] bool due(std::uint32_t nowMs) const noexcept;

    /// Sets the charge, then reads the charger and the gauge, whatever the
    /// steps before did.
    [[nodiscard]] platform::PlatformStatus readChips(std::uint32_t nowMs);

    /// Stores the health and the reading of the charger.
    [[nodiscard]] platform::PlatformStatus readCharger(std::uint32_t nowMs);

    /// Stores the health and the level of the gauge.
    [[nodiscard]] platform::PlatformStatus readGauge(std::uint32_t nowMs);

    /// Leaves out what is old, then tells the status observer the round.
    void publish();

    /// The results of the conversion of the round before, then starts the
    /// next one without waiting. A failure leaves them out; it is not the
    /// outcome of the poll.
    [[nodiscard]] std::optional<ChargerMeasurements> convert();

    /// VBUS_GD, or nothing when it cannot be read.
    [[nodiscard]] std::optional<VbusPresence> readVbus();

    /// Without a good input and with the cell at SYS_MIN or below, the ADC
    /// does not run (p.25): the registers are old, so they are left out.
    void dropUnpowered() noexcept;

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
