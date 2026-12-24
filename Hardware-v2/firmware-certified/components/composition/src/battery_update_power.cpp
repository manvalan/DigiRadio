// uses-cert: stamp-file GOLD 8A71-71A1-FD2F-4166
/// @file
/// The power an update needs, from the battery latch.

#include "composition/battery_update_power.hpp"

namespace composition {

// uses-cert: stamp GOLD 8547-4E5C-609C-CDDD
void BatteryUpdatePower::attach(const power::BatteryLatch& latch) noexcept
{
    latch_ = &latch;
}

// uses-cert: stamp GOLD FC87-4F20-BB37-6259
boot::UpdatePower BatteryUpdatePower::now() const noexcept
{
    const power::BatteryLatch* latch = latch_;
    return latch != nullptr && latch->holdsUpdate()
        ? boot::UpdatePower::TooLow
        : boot::UpdatePower::Enough;
}

}  // namespace composition
