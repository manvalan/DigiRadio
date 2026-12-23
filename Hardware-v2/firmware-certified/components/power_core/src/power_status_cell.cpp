// uses-cert: stamp-file GOLD B908-D625-27E4-27F3
/// @file
/// Copies in and out under the lock.
#include "power/power_status_cell.hpp"

namespace power {

// uses-cert: stamp GOLD 8DBC-1123-2EC9-033A
void PowerStatusCell::onRound(const PowerStatus& status)
{
    const std::lock_guard lock{mutex_};
    last_ = status;
}

// uses-cert: stamp GOLD 6CE5-482F-3AC4-80A7
PowerStatus PowerStatusCell::latest() const
{
    const std::lock_guard lock{mutex_};
    return last_;
}

}  // namespace power
