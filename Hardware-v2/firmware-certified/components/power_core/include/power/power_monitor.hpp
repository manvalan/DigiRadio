// uses-cert: stamp-file GOLD 79A9-EB85-3C37-E13A
/// @file
/// Periodic status of the charger, the gauge and the alert line.
#pragma once

#include <cstdint>
#include <optional>

#include "core/point.hpp"
#include "platform/platform_error.hpp"
#include "power/bq25896.hpp"
#include "power/charge_keeper.hpp"
#include "power/gauge_keeper.hpp"
#include "power/max17048.hpp"
#include "power/power_alert.hpp"
#include "power/power_observers.hpp"
#include "power/power_status.hpp"

namespace power {

/// Keeps the last PowerStatus. The chips are read at most once per
/// kPowerPoll; the alert line is sampled on every poll, because its
/// debounce needs samples much closer than that.
// uses-cert: stamp GOLD A476-10F3-DC90-82C4
class PowerMonitor {
public:
    /// Watches the three parts and drives the charge without reading them
    /// yet.
    // uses-cert: stamp GOLD C893-1551-0972-04AD
    PowerMonitor(Bq25896& charger, GaugeKeeper& gauge, PowerAlert& alert,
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
    [[nodiscard]] platform::PlatformStatus poll(core::Instant<core::ms> now);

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
    // uses-cert: stamp GOLD F0B0-33D5-0CB2-E21F
    struct Round {
        /// When; empty before the first one.
        std::optional<core::Instant<core::ms>> at;
        /// Outcome of that reading.
        platform::PlatformStatus outcome;
        /// The ADC conversion it left running.
        Conversion conversion{Conversion::None};
    };

    /// True before the first reading and once a period has passed.
    [[nodiscard]] bool due(core::Instant<core::ms> now) const noexcept;

    /// Reads the charger, sets the charge, then reads the gauge, whatever
    /// the steps before did.
    [[nodiscard]] platform::PlatformStatus readChips(std::uint32_t nowMs);

    /// Reads the charger, then sets the charge as the reading allows and
    /// stores it. The charge error comes before the read error.
    [[nodiscard]] platform::PlatformStatus chargeRound(std::uint32_t nowMs);

    /// Stores the health and the reading of the charger.
    [[nodiscard]] platform::PlatformStatus storeCharger(
        const platform::PlatformResult<ChargerStatus>& report,
        std::uint32_t nowMs);

    /// Stores the health and the level of the gauge.
    [[nodiscard]] platform::PlatformStatus readGauge(std::uint32_t nowMs);

    /// Leaves out what is old, then tells the status observer the round.
    void publish();

    /// The results of the conversion of the round before, then starts the
    /// next one without waiting. A failure leaves them out; it is not the
    /// outcome of the poll.
    [[nodiscard]] std::optional<ChargerMeasurements> convert();

    /// Without a good input and with the cell at SYS_MIN or below, the ADC
    /// does not run (p.25): the registers are old, so they are left out.
    void dropUnpowered() noexcept;

    Bq25896& charger_;
    GaugeKeeper& gauge_;
    PowerAlert& alert_;
    ChargeKeeper& keeper_;
    PowerStatus status_;
    /// The latest reading of the chips.
    Round round_;
    PowerObservers observers_;
};

}  // namespace power
