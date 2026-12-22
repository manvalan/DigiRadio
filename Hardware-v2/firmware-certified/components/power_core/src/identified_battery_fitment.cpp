// uses-cert: stamp-file GOLD 5B3A-F9D0-A33A-DB2A
/// @file
/// Refusal of a battery on an unidentified charger.
#include "power/identified_battery_fitment.hpp"

namespace power {

// uses-cert: stamp GOLD 46FE-824E-5F80-8D91
BatteryFitted IdentifiedBatteryFitment::fitted() const
{
    return store_.fitted();
}

// uses-cert: stamp GOLD 0A48-74B2-38FC-0EE2
platform::PlatformStatus IdentifiedBatteryFitment::set(
    const platform::ExplicitCommand& command, BatteryFitted fitted)
{
    if (fitted == BatteryFitted::Yes &&
        charger_.identity() != ChargerIdentity::Confirmed) {
        return std::unexpected(platform::PlatformError::WrongDevice);
    }
    return store_.set(command, fitted);
}

}  // namespace power
