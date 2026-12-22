// uses-cert: stamp-file GOLD 6270-1DAE-7F48-C236
/// @file
/// Ways to run several periodic works from one task.

#include "boot/periodic_compose.hpp"

#include <algorithm>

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

// uses-cert: stamp GOLD 6CC4-0437-40C5-5957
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

// uses-cert: stamp GOLD 907D-13ED-DD05-9516
void PeriodicList::tick(core::Instant<core::ms> now)
{
    for (core::IPeriodic* job : std::span(jobs_).first(count_)) {
        job->tick(now);
    }
}

}  // namespace boot
