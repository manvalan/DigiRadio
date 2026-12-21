// uses-cert: stamp-file GOLD C648-D583-9523-919C
/// @file
/// Changes of the alarm table and what fires when.

#include "svc/alarm_schedule.hpp"

#include <cstddef>
#include <expected>
#include <vector>

namespace svc {

// uses-cert: stamp GOLD B622-9373-DD2C-1546
const std::vector<Alarm>& AlarmSchedule::alarms() const noexcept
{
    return alarms_;
}

// uses-cert: stamp GOLD DDC2-BD53-4AB0-4D6C
std::expected<void, AlarmScheduleError> AlarmSchedule::add(const Alarm& alarm)
{
    if (alarms_.size() >= kMaxAlarms) {
        return std::unexpected(AlarmScheduleError::Full);
    }
    alarms_.push_back(alarm);
    return {};
}

// uses-cert: stamp GOLD 9790-E1A7-8437-A98C
std::expected<void, AlarmScheduleError> AlarmSchedule::removeAt(
    std::size_t index)
{
    if (index >= alarms_.size()) {
        return std::unexpected(AlarmScheduleError::NotFound);
    }
    alarms_.erase(alarms_.begin() + static_cast<std::ptrdiff_t>(index));
    return {};
}

// uses-cert: stamp GOLD 3324-1428-269C-86D4
std::expected<void, AlarmScheduleError> AlarmSchedule::replaceAt(
    std::size_t index, const Alarm& alarm)
{
    if (index >= alarms_.size()) {
        return std::unexpected(AlarmScheduleError::NotFound);
    }
    alarms_[index] = alarm;
    return {};
}

}  // namespace svc
