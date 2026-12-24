// uses-cert: stamp-file GOLD 7189-F08C-1424-A5FD
/// @file
/// Copies in and out under the lock.
#include "power/power_status_cell.hpp"

namespace power {

// uses-cert: stamp GOLD FC81-2623-8A7C-F05C
void PowerStatusCell::onRound(
    const PowerStatus& status, const ChargeDecision& charge)
{
    const std::lock_guard lock{mutex_};
    last_ = PowerReport{status, charge, battery_, full_};
}

// uses-cert: stamp GOLD 807B-155D-2AC4-95B1
void PowerStatusCell::onBattery(BatteryState state)
{
    const std::lock_guard lock{mutex_};
    battery_ = state;
    if (last_.has_value()) {
        last_->battery = state;
    }
}

// uses-cert: stamp GOLD C680-5A8C-9093-3C60
void PowerStatusCell::onFullCharge(const std::optional<FullCharge>& full)
{
    const std::lock_guard lock{mutex_};
    full_ = full;
    if (last_.has_value()) {
        last_->full = full;
    }
}

// uses-cert: stamp GOLD 8DA3-5088-62EB-5E2A
PowerStatus PowerStatusCell::latest() const
{
    const std::lock_guard lock{mutex_};
    return last_.value_or(PowerReport{}).status;
}

// uses-cert: stamp GOLD 4C16-ACC8-9F64-B8F2
std::optional<PowerReport> PowerStatusCell::report() const
{
    const std::lock_guard lock{mutex_};
    return last_;
}

}  // namespace power
