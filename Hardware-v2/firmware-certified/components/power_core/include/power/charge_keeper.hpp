// uses-cert: stamp-file GOLD F61A-9568-D30B-2B1E
/// @file
/// Keeps the charge enable as the declared battery requires.
#pragma once

#include "platform/platform_error.hpp"
#include "power/bq25896.hpp"
#include "power/i_battery_fitment.hpp"

namespace power {

/// What the keeper acts on. Both outlive it.
// uses-cert: stamp GOLD B204-62BD-65F4-DD58
struct ChargeKeeperParts {
    /// The charger, already configured by the start-up.
    Bq25896& charger;
    /// The declared battery.
    const IBatteryFitment& fitment;
};

/// Charges a declared battery and no other. It runs in the power task, the
/// only writer of the charger.
// uses-cert: stamp GOLD 25C2-3AC2-C5A4-EC3A
class ChargeKeeper {
public:
    /// Takes the parts without touching them.
    // uses-cert: stamp GOLD B17B-7F94-D490-2E35
    explicit ChargeKeeper(const ChargeKeeperParts& parts) noexcept
        : parts_{parts}
    {
    }

    /// Enables or disables the charge according to the declaration.
    [[nodiscard]] platform::PlatformStatus tick();

    /// The declaration the keeper follows.
    [[nodiscard]] BatteryFitted fitted() const;

private:
    ChargeKeeperParts parts_;
};

}  // namespace power
