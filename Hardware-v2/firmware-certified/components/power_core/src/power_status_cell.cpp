// uses-cert: stamp-file GOLD DCF0-C6C5-0CF3-063F
/// @file
/// Copies in and out under the lock.
#include "power/power_status_cell.hpp"

namespace power {

// uses-cert: stamp GOLD 37C5-3E8A-1118-9D26
void PowerStatusCell::onRound(
    const PowerStatus& status, const ChargeDecision& charge)
{
    const std::lock_guard lock{mutex_};
    last_ = PowerReport{status, charge, battery_, full_};
}

// uses-cert: stamp GOLD 51C1-080C-D8FA-DB24
void PowerStatusCell::onBattery(BatteryState state)
{
    const std::lock_guard lock{mutex_};
    battery_ = state;
    if (last_.has_value()) {
        last_->battery = state;
    }
}

// uses-cert: stamp GOLD B6F2-5796-197C-9A3E
void PowerStatusCell::onFullCharge(const std::optional<FullCharge>& full)
{
    const std::lock_guard lock{mutex_};
    full_ = full;
    if (last_.has_value()) {
        last_->full = full;
    }
}

// uses-cert: stamp GOLD FF86-9A7F-9FE0-68ED
PowerStatus PowerStatusCell::latest() const
{
    const std::lock_guard lock{mutex_};
    return last_.value_or(PowerReport{}).status;
}

// uses-cert: stamp GOLD 3330-BFEA-28A3-1072
std::optional<PowerReport> PowerStatusCell::report() const
{
    const std::lock_guard lock{mutex_};
    return last_;
}

}  // namespace power
