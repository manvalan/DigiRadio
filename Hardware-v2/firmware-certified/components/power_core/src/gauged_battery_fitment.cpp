// uses-cert: stamp-file GOLD C0B9-1901-5F4F-782A
/// @file
/// Refusal of a battery on a board whose gauge never answered.

#include "power/gauged_battery_fitment.hpp"

#include <expected>

namespace power {

// uses-cert: stamp GOLD D7FD-612A-07F3-A9AE
BatteryFitted GaugedBatteryFitment::fitted() const
{
    if (gauge_.state() != GaugeAtStartState::Seen) {
        return BatteryFitted::No;
    }
    return store_.fitted();
}

// uses-cert: stamp GOLD 8A0D-D11A-200D-EFD1
platform::PlatformStatus GaugedBatteryFitment::set(
    const platform::ExplicitCommand& command, BatteryFitted fitted)
{
    if (fitted == BatteryFitted::Yes &&
        gauge_.state() != GaugeAtStartState::Seen) {
        return std::unexpected(platform::PlatformError::GaugeAbsent);
    }
    return store_.set(command, fitted);
}

}  // namespace power
