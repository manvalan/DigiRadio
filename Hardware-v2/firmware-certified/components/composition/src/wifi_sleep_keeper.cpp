// uses-cert: stamp-file GOLD AB7A-6F0C-D0EC-2D4C
/// @file
/// Follows VBUS with the sleep of the Wi-Fi station.

#include "composition/wifi_sleep_keeper.hpp"

namespace composition {

// uses-cert: stamp GOLD 673B-FE9B-6775-5D98
std::optional<boot::SupplyKind> supplyOf(
    const power::PowerStatus& status) noexcept
{
    if (!status.reading || !status.reading->vbus) {
        return std::nullopt;
    }
    if (*status.reading->vbus == power::VbusPresence::Present) {
        return boot::SupplyKind::External;
    }
    return boot::SupplyKind::Battery;
}

// uses-cert: stamp GOLD 7006-5374-69FF-A6CB
WifiSleepKeeper::WifiSleepKeeper(const power::PowerStatusCell& power,
                                 boot::IStationPowerSave& station) noexcept
    : power_{power}, follower_{station}
{
}

// uses-cert: stamp GOLD CEEF-7A36-CCFA-CA33
void WifiSleepKeeper::tick(core::Instant<core::ms> /*now*/)
{
    follower_.follow(supplyOf(power_.latest()));
}

}  // namespace composition
