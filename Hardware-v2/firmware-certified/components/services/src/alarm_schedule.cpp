// uses-cert: stamp-file GOLD 6730-127A-C3CA-C226
/// @file
/// Changes of the alarm table and what fires when.

#include "svc/alarm_schedule.hpp"

#include <cstddef>
#include <expected>
#include <optional>
#include <vector>

namespace svc {

// uses-cert: stamp GOLD 39BA-B4EB-AAD2-2B83
const std::vector<Alarm>& AlarmSchedule::alarms() const noexcept
{
    return alarms_;
}

// uses-cert: stamp GOLD 1122-EA69-FC21-8E17
std::expected<void, AlarmScheduleError> AlarmSchedule::add(const Alarm& alarm)
{
    if (alarms_.size() >= kMaxAlarms) {
        return std::unexpected(AlarmScheduleError::Full);
    }
    alarms_.push_back(alarm);
    return {};
}

// uses-cert: stamp GOLD 0015-7358-E90B-1844
std::expected<void, AlarmScheduleError> AlarmSchedule::removeAt(
    AlarmPosition position)
{
    if (position.value() >= alarms_.size()) {
        return std::unexpected(AlarmScheduleError::NotFound);
    }
    alarms_.erase(alarms_.begin() +
                  static_cast<std::ptrdiff_t>(position.value()));
    return {};
}

// uses-cert: stamp GOLD 1981-C3B9-C5CD-4A46
std::expected<void, AlarmScheduleError> AlarmSchedule::replaceAt(
    AlarmPosition position, const Alarm& alarm)
{
    if (position.value() >= alarms_.size()) {
        return std::unexpected(AlarmScheduleError::NotFound);
    }
    alarms_[position.value()] = alarm;
    return {};
}

// uses-cert: stamp GOLD 77E1-A15B-DBFB-8B06
std::optional<AlarmPosition> AlarmSchedule::due(LocalTime now) const
{
    for (std::size_t index = 0; index < alarms_.size(); ++index) {
        if (alarms_[index].timeUntil(now) == core::Delay<core::s>{0}) {
            // The table holds at most kMaxAlarms: the position is valid.
            return *AlarmPosition::make(index);
        }
    }
    return std::nullopt;
}

// uses-cert: stamp GOLD F360-C4FC-8773-6F03
std::optional<NextAlarm> AlarmSchedule::next(LocalTime now) const
{
    std::optional<NextAlarm> soonest;
    for (std::size_t index = 0; index < alarms_.size(); ++index) {
        const auto until = alarms_[index].timeUntil(now);
        if (until && (!soonest || *until < soonest->fromNow)) {
            soonest = NextAlarm{*AlarmPosition::make(index), *until};
        }
    }
    return soonest;
}

}  // namespace svc
