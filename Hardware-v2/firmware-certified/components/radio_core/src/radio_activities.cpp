// uses-cert: stamp-file GOLD 7D99-DBC4-48B3-78C7
/// @file
/// The periodic jobs of the radio task.

#include "radio/radio_activities.hpp"

#include <algorithm>

#include "radio/activity_constants.hpp"
#include "radio/follow_constants.hpp"

namespace radio {

// uses-cert: stamp GOLD EFD4-1430-F3C2-2B5C
RadioActivities::RadioActivities(const ActivityJobs& jobs,
                                 const core::IMonotonicClock& clock) noexcept
    : periodic_{{{jobs.data, kDataPollPeriod},
                 {jobs.rds, kRdsPollPeriod},
                 {jobs.follow, kFollowIdlePeriod}}},
      clock_(clock),
      ticker_(jobs.slides)
{
}

// uses-cert: stamp GOLD 04DD-C380-852F-43D5
void RadioActivities::afterCommand(RadioService& service)
{
    run(service, periodic_.front().work);
}

// uses-cert: stamp GOLD 45E0-329A-2C35-0831
void RadioActivities::beforeCommand(RadioService& service,
                                    const RadioCommand& command)
{
    IFollowingWork& follow = periodic_.back().work;
    follow.prepareFor(command);
    if (follow.isBusy()) {
        run(service, follow);
    }
}

// uses-cert: stamp GOLD F943-2C0D-2BEA-B910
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

// uses-cert: stamp GOLD 9B01-1345-83B3-219F
core::Instant<core::ms> RadioActivities::nextDue() const
{
    return std::ranges::min_element(periodic_, {}, &PeriodicJob::next)->next;
}

// uses-cert: stamp GOLD 5DAC-7A19-79E4-68F5
void RadioActivities::run(RadioService& service, IFollowingWork& work)
{
    // Another failure says nothing here: the health carries the chip.
    const RadioStatus outcome = service.poll(work);
    if (!outcome && outcome.error() == RadioError::AnalogOff) {
        work.follow(Listening{});
    }
}

}  // namespace radio
