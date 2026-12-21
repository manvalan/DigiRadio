// uses-cert: stamp-file GOLD D60E-DFC0-126D-755E
/// @file
/// Changes of the alarm table and what fires when.

#include "svc/alarm_schedule.hpp"

#include <cstddef>
#include <expected>
#include <optional>
#include <vector>

namespace svc {

// uses-cert: stamp GOLD 0DE9-996A-0656-194D
const std::vector<Alarm>& AlarmSchedule::alarms() const noexcept
{
    return alarms_;
}

// uses-cert: stamp GOLD 22DC-AB8A-B9AD-09EB
std::expected<void, AlarmScheduleError> AlarmSchedule::add(const Alarm& alarm)
{
    if (alarms_.size() >= kMaxAlarms) {
        return std::unexpected(AlarmScheduleError::Full);
    }
    alarms_.push_back(alarm);
    return {};
}

// uses-cert: stamp GOLD 8FC0-41D8-3EC0-D47E
std::expected<void, AlarmScheduleError> AlarmSchedule::removeAt(
    std::size_t index)
{
    if (index >= alarms_.size()) {
        return std::unexpected(AlarmScheduleError::NotFound);
    }
    alarms_.erase(alarms_.begin() + static_cast<std::ptrdiff_t>(index));
    return {};
}

// uses-cert: stamp GOLD E4A6-FE56-BC64-F80B
std::expected<void, AlarmScheduleError> AlarmSchedule::replaceAt(
    std::size_t index, const Alarm& alarm)
{
    if (index >= alarms_.size()) {
        return std::unexpected(AlarmScheduleError::NotFound);
    }
    alarms_[index] = alarm;
    return {};
}

// uses-cert: stamp GOLD AADF-6819-A7A5-25F2
std::optional<std::size_t> AlarmSchedule::due(LocalTime now) const
{
    for (std::size_t index = 0; index < alarms_.size(); ++index) {
        if (alarms_[index].minutesFrom(now) == 0U) {
            return index;
        }
    }
    return std::nullopt;
}

}  // namespace svc
