// uses-cert: stamp-file GOLD 4504-7CF7-E515-0EF2
/// @file
/// The switch-off of an unmanaged battery.
#include "composition/unmanaged_battery_off.hpp"

#include "composition/supply_of.hpp"
#include "power/power_constants.hpp"

namespace composition {

// uses-cert: stamp GOLD 0933-990D-05AE-1C73
void UnmanagedBatteryOff::tick(core::Instant<core::ms> now)
{
    if (!unmanagedOnBattery()) {
        since_.reset();
        acted_ = false;
        return;
    }
    if (!since_) {
        since_ = now;
    }
    if (acted_ || now - *since_ < power::kUnmanagedOnBattery) {
        return;
    }
    acted_ = true;
    // The channel is read for a person's stop only.
    quiet_.begin({power::OffCause::BatteryUnmanaged, commands::Channel::Http,
                  quiet_.plays()},
                 now);
}

// uses-cert: stamp GOLD 263C-3E9A-AD77-7D7B
bool UnmanagedBatteryOff::unmanagedOnBattery() const
{
    const bool never =
        sensors_.gauge.state() == power::GaugeAtStartState::NeverSeen;
    return never &&
        supplyOf(sensors_.power.latest()) == power::SupplyKind::Battery;
}

}  // namespace composition
