// uses-cert: stamp-file GOLD 84BF-0745-18C0-F1D3
/// @file
/// The periodic jobs of the radio task.

#include "radio/radio_activities.hpp"

#include <algorithm>

#include "radio/activity_constants.hpp"

namespace radio {

// uses-cert: stamp GOLD 70AA-51A8-7253-2E58
RadioActivities::RadioActivities(const ActivityJobs& jobs,
                                 const core::IMonotonicClock& clock) noexcept
    : periodic_{{{jobs.data, kDataPollPeriod},
                 {jobs.rds, kRdsPollPeriod}}},
      clock_(clock)
{
}

// uses-cert: stamp GOLD A834-171D-E4A4-20F6
void RadioActivities::afterCommand(RadioService& service)
{
    run(service, periodic_.front().work);
}

// uses-cert: stamp GOLD E445-8E4F-4A67-F25B
void RadioActivities::runDue(RadioService& service)
{
    const core::Instant<core::ms> now = clock_.now();
    PeriodicJob& due =
        *std::ranges::min_element(periodic_, {}, &PeriodicJob::next);
    if (now < due.next) {
        return;
    }
    run(service, due.work);
    // Keeps the pace, but never owes the periods a long read took.
    due.next = std::max(due.next + due.period,
                        clock_.now() + core::Delay<core::ms>{1});
}

// uses-cert: stamp GOLD B79A-75FF-340E-FE59
core::Instant<core::ms> RadioActivities::nextDue() const
{
    return std::ranges::min_element(periodic_, {}, &PeriodicJob::next)->next;
}

// uses-cert: stamp GOLD A44A-B622-D50A-C150
void RadioActivities::run(RadioService& service, IFollowingWork& work)
{
    // Another failure says nothing here: the health carries the chip.
    const RadioStatus outcome = service.poll(work);
    if (!outcome && outcome.error() == RadioError::AnalogOff) {
        work.follow(Listening{});
    }
}

}  // namespace radio
