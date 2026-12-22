// uses-cert: stamp-file GOLD F3E0-B44C-ECE5-E54F
/// @file
/// The periodic jobs of the radio task.

#include "radio/radio_activities.hpp"

#include <algorithm>

#include "radio/activity_constants.hpp"
#include "radio/follow_constants.hpp"

namespace radio {

// uses-cert: stamp GOLD C966-31CB-898A-72B5
RadioActivities::RadioActivities(const ActivityJobs& jobs,
                                 const core::IMonotonicClock& clock) noexcept
    : periodic_{{{jobs.data, kDataPollPeriod},
                 {jobs.rds, kRdsPollPeriod},
                 {jobs.follow, kFollowIdlePeriod}}},
      clock_(clock),
      ticker_(jobs.slides)
{
}

// uses-cert: stamp GOLD 8C49-7E01-A3B9-C0FA
void RadioActivities::afterCommand(RadioService& service)
{
    run(service, periodic_.front().work);
}

// uses-cert: stamp GOLD 3B4D-A65B-186B-1A90
void RadioActivities::beforeCommand(RadioService& service,
                                    const RadioCommand& command)
{
    IFollowingWork& follow = periodic_.back().work;
    follow.prepareFor(command);
    if (follow.isBusy()) {
        run(service, follow);
    }
}

// uses-cert: stamp GOLD 57D9-3CD8-AF38-27CF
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
    due.next = std::max(due.next + due.work.period(due.period),
                        clock_.now() + core::Delay<core::ms>{1});
}

// uses-cert: stamp GOLD BD78-0478-6228-EF80
core::Instant<core::ms> RadioActivities::nextDue() const
{
    return std::ranges::min_element(periodic_, {}, &PeriodicJob::next)->next;
}

// uses-cert: stamp GOLD 55CC-2FAD-CFF5-67BF
void RadioActivities::run(RadioService& service, IFollowingWork& work)
{
    // Another failure says nothing here: the health carries the chip.
    const RadioStatus outcome = service.poll(work);
    if (!outcome && outcome.error() == RadioError::AnalogOff) {
        work.follow(Listening{});
    }
}

}  // namespace radio
