// uses-cert: stamp-file GOLD A174-0333-B8D9-FF15
/// @file
/// The power an update needs, from the battery latch.

#include "composition/battery_update_power.hpp"

namespace composition {

// uses-cert: stamp GOLD 0651-ED85-CDD9-8CB3
void BatteryUpdatePower::attach(const power::BatteryLatch& latch) noexcept
{
    latch_ = &latch;
}

// uses-cert: stamp GOLD AEBC-2F19-1805-91C0
boot::UpdatePower BatteryUpdatePower::now() const noexcept
{
    const power::BatteryLatch* latch = latch_;
    return latch != nullptr && latch->holdsUpdate()
        ? boot::UpdatePower::TooLow
        : boot::UpdatePower::Enough;
}

}  // namespace composition
