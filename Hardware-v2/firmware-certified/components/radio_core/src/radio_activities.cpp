// uses-cert: stamp-file GOLD ACB3-C50D-7F39-9796
/// @file
/// The periodic jobs of the radio task.

#include "radio/radio_activities.hpp"

#include <algorithm>

#include "radio/activity_constants.hpp"

namespace radio {

// uses-cert: stamp GOLD 2ADA-BA98-4EB0-E86E
RadioActivities::RadioActivities(const ActivityJobs& jobs,
                                 const core::IMonotonicClock& clock) noexcept
    : periodic_{{{jobs.data, kDataPollPeriod},
                 {jobs.rds, kRdsPollPeriod}}},
      clock_(clock),
      ticker_(jobs.slides)
{
}

// uses-cert: stamp GOLD 6099-ED44-6D1F-12B9
void RadioActivities::afterCommand(RadioService& service)
{
    run(service, periodic_.front().work);
}

// uses-cert: stamp GOLD 7959-9BBD-A97E-4122
void RadioActivities::runDue(RadioService& service)
{
    ticker_.tick();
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

// uses-cert: stamp GOLD 7B64-B4E1-394B-9CE0
core::Instant<core::ms> RadioActivities::nextDue() const
{
    return std::ranges::min_element(periodic_, {}, &PeriodicJob::next)->next;
}

// uses-cert: stamp GOLD D0EC-19FF-0F0F-2F5B
void RadioActivities::run(RadioService& service, IFollowingWork& work)
{
    // Another failure says nothing here: the health carries the chip.
    const RadioStatus outcome = service.poll(work);
    if (!outcome && outcome.error() == RadioError::AnalogOff) {
        work.follow(Listening{});
    }
}

}  // namespace radio
