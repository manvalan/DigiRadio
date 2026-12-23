// uses-cert: stamp-file GOLD D62A-B36E-1689-978A
/// @file
/// Keeps the charge enable as the declared battery requires.
#pragma once

#include <optional>

#include "core/point.hpp"
#include "platform/platform_error.hpp"
#include "power/bq25896.hpp"
#include "power/charge_decision.hpp"
#include "power/charge_safety.hpp"
#include "power/fault_hold.hpp"
#include "power/i_battery_fitment.hpp"

namespace power {

/// What the keeper acts on. The charger and the fitment outlive it.
// uses-cert: stamp GOLD 7FBD-4897-D3C1-2C6B
struct ChargeKeeperParts {
    /// The charger, already configured by the start-up.
    Bq25896& charger;
    /// The declared battery.
    const IBatteryFitment& fitment;
    /// How the start-up ended; nothing charges unless it ended well.
    ChargeSafety safety;
};

/// Charges a declared battery and no other, and none while a fault is
/// present or cooling. It runs in the power task, the
/// only writer of the charger.
// uses-cert: stamp GOLD 121F-7BDD-03DB-13F8
class ChargeKeeper {
public:
    /// Takes the parts without touching them.
    // uses-cert: stamp GOLD B17B-7F94-D490-2E35
    explicit ChargeKeeper(const ChargeKeeperParts& parts) noexcept
        : parts_{parts}
    {
    }

    /// Enables or disables the charge according to the declaration and to
    /// the faults just read; no faults, after a failed read, is a fault.
    /// After a failed start-up it only keeps the charge off and returns the
    /// error of the start-up.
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

    /// Writes CHG_CONFIG as the decision wants and records the outcome.
    [[nodiscard]] platform::PlatformStatus apply(ChargeDecision wanted);

    ChargeKeeperParts parts_;
    FaultHold hold_;
    ChargeDecision decision_;
};

}  // namespace power
