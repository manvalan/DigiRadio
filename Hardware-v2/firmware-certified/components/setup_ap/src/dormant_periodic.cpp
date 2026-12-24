// uses-cert: stamp-file GOLD 87E8-5EA5-9354-22CA
/// @file
/// A periodic work that waits to be woken.

#include "setup_ap/dormant_periodic.hpp"

namespace setup_ap {

// uses-cert: stamp GOLD A487-6856-9BA8-EBC9
DormantPeriodic::DormantPeriodic(core::IPeriodic& work) noexcept
    : work_(work)
{
}

// uses-cert: stamp GOLD 10FF-BAC9-02E2-1825
void DormantPeriodic::wake() noexcept
{
    awake_.store(true);
}

// uses-cert: stamp GOLD C1D8-0593-354E-E5EB
void DormantPeriodic::tick(core::Instant<core::ms> now)
{
    if (awake_.load()) {
        work_.tick(now);
    }
}

}  // namespace setup_ap
