// uses-cert: stamp-file GOLD 71BB-71D2-4489-C1C7
/// @file
/// From the declared battery to the charge enable.
#include "power/charge_keeper.hpp"

namespace power {

// uses-cert: stamp GOLD E644-1BFE-5B35-8AB9
platform::PlatformStatus ChargeKeeper::tick()
{
    const auto failed = parts_.safety.failure();
    if (failed.has_value()) {
        // The start-up error is the first one and the one reported.
        (void)parts_.charger.setCharge(ChargeEnable::Disabled);
        return std::unexpected(*failed);
    }
    const ChargeEnable wanted = fitted() == BatteryFitted::Yes
        ? ChargeEnable::Enabled
        : ChargeEnable::Disabled;
    return parts_.charger.setCharge(wanted);
}

// uses-cert: stamp GOLD 1772-6C64-7875-74F0
BatteryFitted ChargeKeeper::fitted() const
{
    return parts_.fitment.fitted();
}

}  // namespace power
