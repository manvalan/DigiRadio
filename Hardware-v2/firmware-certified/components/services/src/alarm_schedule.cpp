// uses-cert: stamp-file GOLD F98A-0C41-A913-0B3B
/// @file
/// Changes of the alarm table and what fires when.

#include "svc/alarm_schedule.hpp"

#include <cstddef>
#include <expected>
#include <optional>
#include <vector>

namespace svc {

// uses-cert: stamp GOLD 0890-861B-227A-AEEF
const std::vector<Alarm>& AlarmSchedule::alarms() const noexcept
{
    return alarms_;
}

// uses-cert: stamp GOLD 715F-1EA9-7DFA-1CEA
std::expected<void, AlarmScheduleError> AlarmSchedule::add(const Alarm& alarm)
{
    if (alarms_.size() >= kMaxAlarms) {
        return std::unexpected(AlarmScheduleError::Full);
    }
    alarms_.push_back(alarm);
    return {};
}

// uses-cert: stamp GOLD D983-84ED-2221-DB2B
std::expected<void, AlarmScheduleError> AlarmSchedule::removeAt(
    std::size_t index)
{
    if (index >= alarms_.size()) {
        return std::unexpected(AlarmScheduleError::NotFound);
    }
    alarms_.erase(alarms_.begin() + static_cast<std::ptrdiff_t>(index));
    return {};
}

// uses-cert: stamp GOLD 980B-CD4B-F5B1-3CD8
std::expected<void, AlarmScheduleError> AlarmSchedule::replaceAt(
    std::size_t index, const Alarm& alarm)
{
    if (index >= alarms_.size()) {
        return std::unexpected(AlarmScheduleError::NotFound);
    }
    alarms_[index] = alarm;
    return {};
}

// uses-cert: stamp GOLD FEEB-E5C2-08E2-084D
std::optional<std::size_t> AlarmSchedule::due(LocalTime now) const
{
    for (std::size_t index = 0; index < alarms_.size(); ++index) {
        if (alarms_[index].minutesFrom(now) == 0U) {
            return index;
        }
    }
    return std::nullopt;
}

// uses-cert: stamp GOLD 763B-81D4-0AC3-F0D7
std::optional<NextAlarm> AlarmSchedule::next(LocalTime now) const
{
    std::optional<NextAlarm> soonest;
    for (std::size_t index = 0; index < alarms_.size(); ++index) {
        const auto minutes = alarms_[index].minutesFrom(now);
        if (minutes && (!soonest || *minutes < soonest->minutesFromNow)) {
            soonest = NextAlarm{index, *minutes};
        }
    }
    return soonest;
}

}  // namespace svc
