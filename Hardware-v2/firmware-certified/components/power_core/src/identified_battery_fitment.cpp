// uses-cert: stamp-file GOLD 78DB-DA74-E89C-F5C3
/// @file
/// Refusal of a battery on an unidentified charger.
#include "power/identified_battery_fitment.hpp"

namespace power {

// uses-cert: stamp GOLD 6272-9082-510B-9754
BatteryFitted IdentifiedBatteryFitment::fitted() const
{
    return store_.fitted();
}

// uses-cert: stamp GOLD F206-9C46-3470-25FD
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
