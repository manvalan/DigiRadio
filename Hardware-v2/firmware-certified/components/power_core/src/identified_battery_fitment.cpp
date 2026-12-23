// uses-cert: stamp-file GOLD A187-0606-5CEB-820C
/// @file
/// Refusal of a battery on an unidentified charger.
#include "power/identified_battery_fitment.hpp"

namespace power {

// uses-cert: stamp GOLD BAAE-E47A-E7D1-5812
BatteryFitted IdentifiedBatteryFitment::fitted() const
{
    return store_.fitted();
}

// uses-cert: stamp GOLD B4CA-AFD3-9B61-A9C3
platform::PlatformStatus IdentifiedBatteryFitment::set(
    const platform::ExplicitCommand& command, BatteryFitted fitted)
{
    if (fitted == BatteryFitted::Yes &&
        charger_.bootIdentity() != BootIdentity::Identified) {
        return std::unexpected(platform::PlatformError::ChargerNotIdentified);
    }
    return store_.set(command, fitted);
}

}  // namespace power
