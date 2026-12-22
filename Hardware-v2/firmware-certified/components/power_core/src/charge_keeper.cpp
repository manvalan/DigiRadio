// uses-cert: stamp-file GOLD 7763-E572-5E8D-8648
/// @file
/// From the declared battery to the charge enable.
#include "power/charge_keeper.hpp"

namespace power {

// uses-cert: stamp GOLD 7940-5E75-DC62-576E
platform::PlatformStatus ChargeKeeper::tick()
{
    const ChargeEnable wanted = fitted() == BatteryFitted::Yes
        ? ChargeEnable::Enabled
        : ChargeEnable::Disabled;
    return parts_.charger.setCharge(wanted);
}

// uses-cert: stamp GOLD ECBD-0E19-EA27-F9B2
BatteryFitted ChargeKeeper::fitted() const
{
    return parts_.fitment.fitted();
}

}  // namespace power
