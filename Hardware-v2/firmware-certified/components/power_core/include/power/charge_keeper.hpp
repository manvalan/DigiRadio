// uses-cert: stamp-file GOLD 498E-BBBD-5BBE-0CAE
/// @file
/// Keeps the charge enable as the declared battery requires.
#pragma once

#include "platform/platform_error.hpp"
#include "power/bq25896.hpp"
#include "power/charge_safety.hpp"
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

/// Charges a declared battery and no other. It runs in the power task, the
/// only writer of the charger.
// uses-cert: stamp GOLD 7C44-6AF6-A6E6-0EB5
class ChargeKeeper {
public:
    /// Takes the parts without touching them.
    // uses-cert: stamp GOLD B17B-7F94-D490-2E35
    explicit ChargeKeeper(const ChargeKeeperParts& parts) noexcept
        : parts_{parts}
    {
    }

    /// Enables or disables the charge according to the declaration. After a
    /// failed start-up it only keeps the charge off and returns the error of
    /// the start-up.
    [[nodiscard]] platform::PlatformStatus tick();

    /// The declaration the keeper follows.
    [[nodiscard]] BatteryFitted fitted() const;

private:
    ChargeKeeperParts parts_;
};

}  // namespace power
