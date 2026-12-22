// uses-cert: stamp-file GOLD 3772-4318-F3C0-71B7
/// @file
/// The periodic jobs of the radio task.

#include "radio/radio_activities.hpp"

#include <algorithm>

#include "radio/activity_constants.hpp"

namespace radio {

// uses-cert: stamp GOLD 7B97-4AD0-F2DD-9E69
RadioActivities::RadioActivities(const ActivityJobs& jobs,
                                 const core::IMonotonicClock& clock) noexcept
    : jobs_(jobs), clock_(clock)
{
}

// uses-cert: stamp GOLD 86AE-93F5-81D8-FDF1
void RadioActivities::afterCommand(RadioService& service)
{
    readData(service);
}

// uses-cert: stamp GOLD C827-AA49-85A8-9306
void RadioActivities::runDue(RadioService& service)
{
    const core::Instant<core::ms> now = clock_.now();
    if (now < schedule_.nextData) {
        return;
    }
    readData(service);
    // Keeps the pace, but never owes the periods a long read took.
    schedule_.nextData =
        std::max(schedule_.nextData + kDataPollPeriod,
                 clock_.now() + core::Delay<core::ms>{1});
}

// uses-cert: stamp GOLD 5A23-BC04-597B-8167
core::Instant<core::ms> RadioActivities::nextDue() const
{
    return schedule_.nextData;
}

// uses-cert: stamp GOLD 2469-5BD0-C65D-F6CA
void RadioActivities::readData(RadioService& service)
{
    // Another failure says nothing here: the health carries the chip.
    const RadioStatus outcome = service.poll(jobs_.data);
    if (!outcome && outcome.error() == RadioError::AnalogOff) {
        jobs_.data.follow(Listening{});
    }
}

}  // namespace radio
