// uses-cert: stamp-file GOLD 7D48-8D9F-E01A-5EEF
/// @file
/// The declared battery, accepted only for an identified charger.
#pragma once

#include "platform/explicit_command.hpp"
#include "platform/platform_error.hpp"
#include "power/bq25896.hpp"
#include "power/i_battery_fitment.hpp"

namespace power {

/// Guards a fitment store: "a battery is fitted" is refused with
/// ChargerNotIdentified unless the start of the charger identified a
/// BQ25896. The verdict of the start holds until restart, like the failed
/// charger check: a later read of REG14 does not accept the battery. It is
/// also refused before the start. "No battery" and the reading of the
/// declaration pass through.
// uses-cert: stamp GOLD AA2B-38CC-755B-142C
class IdentifiedBatteryFitment final : public IBatteryFitment {
public:
    /// Both must outlive this object.
    // uses-cert: stamp GOLD 4324-7370-1DC2-4547
    IdentifiedBatteryFitment(IBatteryFitment& store,
                             const Bq25896& charger) noexcept
        : store_{store}, charger_{charger}
    {
    }

    /// The declaration of the store.
    [[nodiscard]] BatteryFitted fitted() const override;

    /// Passes the declaration to the store, unless it is Yes and the start
    /// did not identify the charger; then nothing is stored.
    [[nodiscard]] platform::PlatformStatus set(
        const platform::ExplicitCommand& command,
        BatteryFitted fitted) override;

private:
    IBatteryFitment& store_;
    const Bq25896& charger_;
};

}  // namespace power
