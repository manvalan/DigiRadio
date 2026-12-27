// uses-cert: stamp-file GOLD 458D-5BA1-B1D3-C824
/// @file
/// The next alarm that powers the radio on.
#include "svc/next_alarm_view.hpp"

#include <algorithm>

namespace svc {

// uses-cert: stamp GOLD 5519-6280-65B6-3DE4
std::optional<core::Delay<core::s>> nextPowerOnIn(
    const AlarmSchedule& schedule, LocalTime now) noexcept
{
    std::optional<core::Delay<core::s>> soonest;
    for (const Alarm& alarm : schedule.alarms()) {
        const auto until = alarm.timeUntil(now);
        if (until && alarm.spec().action == AlarmAction::TurnOn) {
            soonest = soonest ? std::min(*soonest, *until) : *until;
        }
    }
    return soonest;
}

// uses-cert: stamp GOLD 2A65-B699-67C7-4515
std::optional<core::Delay<core::s>> NoAlarmsView::nextIn(
    core::Instant<core::ms> /*at*/) const
{
    return std::nullopt;
}

}  // namespace svc
