// uses-cert: stamp-file GOLD FE6C-832F-476B-8069
/// @file
/// Copies in and out under the lock.
#include "power/power_status_cell.hpp"

namespace power {

// uses-cert: stamp GOLD E787-522A-4F78-351F
void PowerStatusCell::onRound(
    const PowerStatus& status, const ChargeDecision& charge)
{
    const std::lock_guard lock{mutex_};
    last_ = PowerReport{status, charge};
}

// uses-cert: stamp GOLD D132-66F5-8EE8-6956
PowerStatus PowerStatusCell::latest() const
{
    const std::lock_guard lock{mutex_};
    return last_.value_or(PowerReport{}).status;
}

// uses-cert: stamp GOLD C3B1-C665-36B8-DA54
std::optional<PowerReport> PowerStatusCell::report() const
{
    const std::lock_guard lock{mutex_};
    return last_;
}

}  // namespace power
