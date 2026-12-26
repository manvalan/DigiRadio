// uses-cert: stamp-file GOLD 2262-F985-8F35-6B81
/// @file
/// Keeps the charge enable as the declared battery requires.
#pragma once

#include <optional>

#include "core/point.hpp"
#include "platform/platform_error.hpp"
#include "power/bq25896.hpp"
#include "power/charge_decision.hpp"
#include "power/charge_level.hpp"
#include "power/charge_safety.hpp"
#include "power/charge_temperature.hpp"
#include "power/charger_upkeep.hpp"
#include "power/fault_hold.hpp"
#include "power/gauge_at_start.hpp"
#include "power/i_battery_fitment.hpp"

namespace power {

/// What the keeper acts on. The charger and the fitment outlive it.
// uses-cert: stamp GOLD 8D71-299A-DBEF-8DB1
struct ChargeKeeperParts {
    /// The charger, already configured by the start-up.
    Bq25896& charger;
    /// The declared battery.
    const IBatteryFitment& fitment;
    /// How the start-up ended; nothing charges unless it ended well.
    ChargeSafety safety;
    /// The charge current the start-up asked for, kept for every new one.
    ChargeLimit limit;
    /// Whether the gauge answered since the boot; nothing leaves the
    /// battery as the fitment declares it.
    const GaugeAtStart* gauge{nullptr};
};

/// Charges a declared battery and no other, and none while a fault is
/// present or cooling. It runs in the power task, the
/// only writer of the charger.
// uses-cert: stamp GOLD A703-8A7D-ABE7-F4B8
class ChargeKeeper {
public:
    /// Takes the parts without touching them.
    // uses-cert: stamp GOLD 6B59-01E2-AFA4-2425
    explicit ChargeKeeper(const ChargeKeeperParts& parts) noexcept
        : parts_{parts}, upkeep_{parts.charger, parts.limit, parts.safety}
    {
    }

    /// Takes the die reading and verdict the next tick follows; Unknown
    /// until the first call, which holds nothing.
    void noteTemperature(const DieNote& note) noexcept;

    /// Takes the charge of the cell the next tick follows; nothing keeps
    /// what was known. Unknown until the first reading, which holds nothing.
    void noteCharge(const std::optional<StateOfCharge>& charge) noexcept;

    /// Keeps the safe configuration first (ChargerUpkeep), then enables or
    /// disables the charge according to the declaration, the faults just
    /// read and the temperature; no faults, after a failed read, is a
    /// fault. While the start-up has not succeeded it only keeps the charge
    /// off and returns the error of the start-up; otherwise the charge
    /// error, then the error of the upkeep.
    [[nodiscard]] platform::PlatformStatus tick(
        const std::optional<FaultReading>& faults,
        core::Instant<core::ms> now);

    /// The declaration the keeper follows.
    [[nodiscard]] BatteryFitted fitted() const;

    /// What the last tick decided.
    [[nodiscard]] const ChargeDecision& decision() const noexcept;

private:
    /// Whether the board never saw its gauge, so the battery is unmanaged.
    [[nodiscard]] bool unmanaged() const noexcept;

    /// The reason that holds the charge, given what the faults say.
    [[nodiscard]] ChargeHoldReason reasonOf(
        BatteryFitted battery, ChargeHoldReason faultHold) const;

    /// Gives the faults and the charge of this round to their rules.
    void observe(const std::optional<FaultReading>& faults,
                 core::Instant<core::ms> now) noexcept;

    /// The decision this tick wants, before it is written.
    [[nodiscard]] ChargeDecision wantedAt(core::Instant<core::ms> now) const;

    /// The fault hold, else Temperature, else Full, else None.
    [[nodiscard]] ChargeHoldReason heldBy(
        ChargeHoldReason faultHold) const noexcept;

    /// Writes CHG_CONFIG as the decision wants and records the outcome.
    [[nodiscard]] platform::PlatformStatus apply(ChargeDecision wanted);

    ChargeKeeperParts parts_;
    ChargerUpkeep upkeep_;
    FaultHold hold_;
    ChargeDecision decision_;
    DieNote temperature_{};
    FullChargeRule level_;
    std::optional<StateOfCharge> charge_{};
};

}  // namespace power
