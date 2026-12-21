// uses-cert: stamp-file GOLD 4233-AD92-BB9D-FD4D
/// @file
/// Ways to run several periodic works from one task.

#include "boot/periodic_compose.hpp"

namespace boot {

// uses-cert: stamp GOLD 50D3-638B-ECBC-9470
PeriodicPair::PeriodicPair(IPeriodic& first, IPeriodic& second) noexcept
    : first_(first), second_(second)
{
}

// uses-cert: stamp GOLD 6614-BAE7-9143-40A3
void PeriodicPair::tick(std::uint32_t nowMs)
{
    first_.tick(nowMs);
    second_.tick(nowMs);
}

// uses-cert: stamp GOLD 50B4-E79F-DC7D-D340
ThrottledPeriodic::ThrottledPeriodic(IPeriodic& work,
                                     std::uint32_t periodMs) noexcept
    : work_(work), periodMs_(periodMs)
{
}

// uses-cert: stamp GOLD A38D-2F54-3204-CD20
void ThrottledPeriodic::tick(std::uint32_t nowMs)
{
    if (hasTicked_ && nowMs - lastMs_ < periodMs_) {
        return;
    }
    hasTicked_ = true;
    lastMs_ = nowMs;
    work_.tick(nowMs);
}

}  // namespace boot
