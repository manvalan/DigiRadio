// uses-cert: stamp-file GOLD 5390-A061-AF2E-18CF
/// @file
/// Keeps the charge enable as the declared battery requires.
#pragma once

#include <optional>

#include "core/point.hpp"
#include "platform/platform_error.hpp"
#include "power/bq25896.hpp"
#include "power/charge_decision.hpp"
#include "power/charge_safety.hpp"
#include "power/charge_temperature.hpp"
#include "power/charger_upkeep.hpp"
#include "power/fault_hold.hpp"
#include "power/i_battery_fitment.hpp"

namespace power {

/// What the keeper acts on. The charger and the fitment outlive it.
// uses-cert: stamp GOLD BE7B-C362-3E45-8A7B
struct ChargeKeeperParts {
    /// The charger, already configured by the start-up.
    Bq25896& charger;
    /// The declared battery.
    const IBatteryFitment& fitment;
    /// How the start-up ended; nothing charges unless it ended well.
    ChargeSafety safety;
    /// The charge current the start-up asked for, kept for every new one.
    ChargeLimit limit;
};

/// Charges a declared battery and no other, and none while a fault is
/// present or cooling. It runs in the power task, the
/// only writer of the charger.
// uses-cert: stamp GOLD 76A1-FCD1-F7B9-A4D0
class ChargeKeeper {
public:
    /// Takes the parts without touching them.
    // uses-cert: stamp GOLD 0D03-3E3F-93B8-F50E
    explicit ChargeKeeper(const ChargeKeeperParts& parts) noexcept
        : parts_{parts}, upkeep_{parts.charger, parts.limit, parts.safety}
    {
    }

    /// Takes the temperature verdict the next tick follows; Unknown until
    /// the first call, which holds nothing.
    void noteTemperature(TemperatureVerdict verdict) noexcept;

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
    /// The reason that holds the charge, given what the faults say.
    [[nodiscard]] ChargeHoldReason reasonOf(
        BatteryFitted battery, ChargeHoldReason faultHold) const;

    /// The decision this tick wants, before it is written.
    [[nodiscard]] ChargeDecision wantedAt(core::Instant<core::ms> now) const;

    /// The fault hold, or Temperature when only the temperature holds.
    [[nodiscard]] ChargeHoldReason heldBy(
        ChargeHoldReason faultHold) const noexcept;

    /// Writes CHG_CONFIG as the decision wants and records the outcome.
    [[nodiscard]] platform::PlatformStatus apply(ChargeDecision wanted);

    ChargeKeeperParts parts_;
    ChargerUpkeep upkeep_;
    FaultHold hold_;
    ChargeDecision decision_;
    TemperatureVerdict temperature_{TemperatureVerdict::Unknown};
};

}  // namespace power
