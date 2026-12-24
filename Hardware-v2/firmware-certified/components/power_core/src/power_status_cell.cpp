// uses-cert: stamp-file GOLD D9AA-C208-3B46-AF23
/// @file
/// Copies in and out under the lock.
#include "power/power_status_cell.hpp"

namespace power {

// uses-cert: stamp GOLD 00C6-0322-D278-E41A
void PowerStatusCell::onRound(
    const PowerStatus& status, const ChargeDecision& charge)
{
    const std::lock_guard lock{mutex_};
    last_ = PowerReport{status, charge, battery_};
}

// uses-cert: stamp GOLD 0F5D-793F-E24B-F6AB
void PowerStatusCell::onBattery(BatteryState state)
{
    const std::lock_guard lock{mutex_};
    battery_ = state;
    if (last_.has_value()) {
        last_->battery = state;
    }
}

// uses-cert: stamp GOLD 59D0-F8CD-994E-AED6
PowerStatus PowerStatusCell::latest() const
{
    const std::lock_guard lock{mutex_};
    return last_.value_or(PowerReport{}).status;
}

// uses-cert: stamp GOLD 3B74-AC84-D935-606F
std::optional<PowerReport> PowerStatusCell::report() const
{
    const std::lock_guard lock{mutex_};
    return last_;
}

}  // namespace power
