// uses-cert: stamp-file GOLD F932-5EA5-405B-0CDC
/// @file
/// Ways to run several periodic works from one task.

#include "boot/periodic_compose.hpp"

#include <algorithm>

namespace boot {

// uses-cert: stamp GOLD 97B3-E441-C289-6E33
PeriodicPair::PeriodicPair(core::IPeriodic& first,
                           core::IPeriodic& second) noexcept
    : first_(first), second_(second)
{
}

// uses-cert: stamp GOLD 822D-4CDD-E912-4630
void PeriodicPair::tick(core::Instant<core::ms> now)
{
    first_.tick(now);
    second_.tick(now);
}

// uses-cert: stamp GOLD 4ACB-FF3D-A196-9310
ThrottledPeriodic::ThrottledPeriodic(core::IPeriodic& work,
                                     core::Delay<core::ms> period) noexcept
    : work_(work), period_(period)
{
}

// uses-cert: stamp GOLD 5471-5D20-BC5E-1D86
void ThrottledPeriodic::tick(core::Instant<core::ms> now)
{
    if (last_ && now - *last_ < period_) {
        return;
    }
    last_ = now;
    work_.tick(now);
}

// uses-cert: stamp GOLD 1F95-3965-1DDF-3384
std::expected<PeriodicList, PeriodicListError> PeriodicList::make(
    std::span<core::IPeriodic* const> jobs)
{
    if (jobs.size() > kMaxPeriodicJobs) {
        return std::unexpected(PeriodicListError::TooMany);
    }
    if (std::ranges::find(jobs, nullptr) != jobs.end()) {
        return std::unexpected(PeriodicListError::MissingJob);
    }
    PeriodicList list;
    std::ranges::copy(jobs, list.jobs_.begin());
    list.count_ = jobs.size();
    return list;
}

// uses-cert: stamp GOLD 17C9-026D-E11E-91B0
void PeriodicList::tick(core::Instant<core::ms> now)
{
    for (core::IPeriodic* job : std::span(jobs_).first(count_)) {
        job->tick(now);
    }
}

}  // namespace boot
