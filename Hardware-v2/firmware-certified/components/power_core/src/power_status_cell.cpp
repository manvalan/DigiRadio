// uses-cert: stamp-file GOLD E2E0-3C48-A3AB-C599
/// @file
/// Copies in and out under the lock.
#include "power/power_status_cell.hpp"

namespace power {

// uses-cert: stamp GOLD 2686-697E-78EA-C000
void PowerStatusCell::onRound(
    const PowerStatus& status, const ChargeDecision& charge)
{
    const std::lock_guard lock{mutex_};
    last_ = PowerReport{status, charge, battery_};
}

// uses-cert: stamp GOLD 1A3F-3199-2350-721B
void PowerStatusCell::onBattery(BatteryState state)
{
    const std::lock_guard lock{mutex_};
    battery_ = state;
    if (last_.has_value()) {
        last_->battery = state;
    }
}

// uses-cert: stamp GOLD 1837-F221-D88D-C1A8
PowerStatus PowerStatusCell::latest() const
{
    const std::lock_guard lock{mutex_};
    return last_.value_or(PowerReport{}).status;
}

// uses-cert: stamp GOLD F53A-89BF-E302-4B03
std::optional<PowerReport> PowerStatusCell::report() const
{
    const std::lock_guard lock{mutex_};
    return last_;
}

}  // namespace power
