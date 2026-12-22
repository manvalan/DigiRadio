// uses-cert: stamp-file GOLD CB6E-99F2-CE39-CE02
/// @file
/// Ways to run several periodic works from one task.

#include "boot/periodic_compose.hpp"

namespace boot {

// uses-cert: stamp GOLD 74E5-142F-CE15-D09C
PeriodicPair::PeriodicPair(core::IPeriodic& first,
                           core::IPeriodic& second) noexcept
    : first_(first), second_(second)
{
}

// uses-cert: stamp GOLD CCB2-34DB-AEFA-F78B
void PeriodicPair::tick(core::Instant<core::ms> now)
{
    first_.tick(now);
    second_.tick(now);
}

// uses-cert: stamp GOLD 1AD6-9758-606A-EE43
ThrottledPeriodic::ThrottledPeriodic(core::IPeriodic& work,
                                     core::Delay<core::ms> period) noexcept
    : work_(work), period_(period)
{
}

// uses-cert: stamp GOLD 6D9A-FD1D-88BB-6BB7
void ThrottledPeriodic::tick(core::Instant<core::ms> now)
{
    if (last_ && now - *last_ < period_) {
        return;
    }
    last_ = now;
    work_.tick(now);
}

}  // namespace boot
