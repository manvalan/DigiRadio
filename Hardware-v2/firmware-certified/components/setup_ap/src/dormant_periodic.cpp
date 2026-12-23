// uses-cert: stamp-file GOLD 6349-C32D-5F06-C863
/// @file
/// A periodic work that waits to be woken.

#include "setup_ap/dormant_periodic.hpp"

namespace setup_ap {

// uses-cert: stamp GOLD 4B0F-99B6-BB75-7555
DormantPeriodic::DormantPeriodic(core::IPeriodic& work) noexcept
    : work_(work)
{
}

// uses-cert: stamp GOLD 7227-BC57-49D3-0D21
void DormantPeriodic::wake() noexcept
{
    awake_.store(true);
}

// uses-cert: stamp GOLD A2E3-3215-31A1-CDFB
void DormantPeriodic::tick(core::Instant<core::ms> now)
{
    if (awake_.load()) {
        work_.tick(now);
    }
}

}  // namespace setup_ap
