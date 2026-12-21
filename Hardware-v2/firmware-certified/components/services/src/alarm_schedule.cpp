// uses-cert: stamp-file GOLD C5AC-A917-9D86-E2AA
/// @file
/// Changes of the alarm table and what fires when.

#include "svc/alarm_schedule.hpp"

#include <expected>
#include <vector>

namespace svc {

// uses-cert: stamp GOLD C482-83CE-7CBC-951A
const std::vector<Alarm>& AlarmSchedule::alarms() const noexcept
{
    return alarms_;
}

// uses-cert: stamp GOLD BBD0-A5E6-28B8-3254
std::expected<void, AlarmScheduleError> AlarmSchedule::add(const Alarm& alarm)
{
    if (alarms_.size() >= kMaxAlarms) {
        return std::unexpected(AlarmScheduleError::Full);
    }
    alarms_.push_back(alarm);
    return {};
}

}  // namespace svc
