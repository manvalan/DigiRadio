// uses-cert: stamp-file GOLD ADE4-814B-EAD3-E946
/// @file
/// The declared battery, accepted only for an identified charger.
#pragma once

#include "platform/explicit_command.hpp"
#include "platform/platform_error.hpp"
#include "power/bq25896.hpp"
#include "power/i_battery_fitment.hpp"

namespace power {

/// Guards a fitment store: "a battery is fitted" is refused with
/// WrongDevice while REG14 has not named a BQ25896. "No battery" and the
/// reading of the declaration pass through.
// uses-cert: stamp GOLD AB80-8926-C55A-CBA6
class IdentifiedBatteryFitment final : public IBatteryFitment {
public:
    /// Both must outlive this object.
    // uses-cert: stamp GOLD 7084-B73A-FA9A-5598
    IdentifiedBatteryFitment(IBatteryFitment& store,
                             const Bq25896& charger) noexcept
        : store_{store}, charger_{charger}
    {
    }

    /// The declaration of the store.
    [[nodiscard]] BatteryFitted fitted() const override;

    /// Passes the declaration to the store, unless it is Yes and the
    /// charger is not identified; then nothing is stored.
    [[nodiscard]] platform::PlatformStatus set(
        const platform::ExplicitCommand& command,
        BatteryFitted fitted) override;

private:
    IBatteryFitment& store_;
    const Bq25896& charger_;
};

}  // namespace power
