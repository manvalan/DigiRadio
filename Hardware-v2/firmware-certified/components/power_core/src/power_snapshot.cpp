// uses-cert: stamp-file GOLD 9ECC-C1CF-5BC4-08AB
/// @file
/// The locked cell of the power snapshot.
#include "power/power_snapshot.hpp"

namespace power {

// uses-cert: stamp GOLD 8BF6-C15D-197C-ED94
void PowerSnapshotCell::publish(const PowerSnapshot& next)
{
    const std::lock_guard<std::mutex> lock{mutex_};
    latest_ = next;
}

// uses-cert: stamp GOLD 7FB6-E147-A788-9B02
std::optional<PowerSnapshot> PowerSnapshotCell::snapshot() const
{
    const std::lock_guard<std::mutex> lock{mutex_};
    return latest_;
}

}  // namespace power
