// uses-cert: stamp-file GOLD D108-FBA9-71F1-7426
/// @file
/// The periodic jobs of the radio task.

#include "radio/radio_activities.hpp"

#include <algorithm>

#include "radio/activity_constants.hpp"
#include "radio/follow_constants.hpp"

namespace radio {

// uses-cert: stamp GOLD C30E-5192-F65A-4409
RadioActivities::RadioActivities(const ActivityJobs& jobs,
                                 const core::IMonotonicClock& clock) noexcept
    : periodic_{{{jobs.data, kDataPollPeriod},
                 {jobs.rds, kRdsPollPeriod},
                 {jobs.follow, kFollowIdlePeriod}}},
      clock_(clock)
{
}

// uses-cert: stamp GOLD DBB0-97C6-5093-53BB
void RadioActivities::afterCommand(RadioService& service)
{
    run(service, periodic_.front().work);
}

// uses-cert: stamp GOLD ABDE-3BEB-AA4B-F396
void RadioActivities::beforeCommand(RadioService& service,
                                    const RadioCommand& command)
{
    IFollowingWork& follow = periodic_.back().work;
    follow.prepareFor(command);
    if (follow.isBusy()) {
        run(service, follow);
    }
}

// uses-cert: stamp GOLD 15A2-40D5-9BE6-C497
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
    due.next = std::max(due.next + due.work.period(due.period),
                        clock_.now() + core::Delay<core::ms>{1});
}

// uses-cert: stamp GOLD DD3C-2DDD-2C6B-BDC5
core::Instant<core::ms> RadioActivities::nextDue() const
{
    return std::ranges::min_element(periodic_, {}, &PeriodicJob::next)->next;
}

// uses-cert: stamp GOLD 0FE0-E85F-F3CD-A4FF
void RadioActivities::run(RadioService& service, IFollowingWork& work)
{
    // Another failure says nothing here: the health carries the chip.
    const RadioStatus outcome = service.poll(work);
    if (!outcome && outcome.error() == RadioError::AnalogOff) {
        work.follow(Listening{});
    }
}

}  // namespace radio
