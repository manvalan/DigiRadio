// uses-cert: stamp-file GOLD 7161-CFC3-740C-9D22
/// @file
/// Changes of the alarm table and what fires when.

#include "svc/alarm_schedule.hpp"

#include <cstddef>
#include <expected>
#include <optional>
#include <vector>

namespace svc {

// uses-cert: stamp GOLD D7A7-4726-3313-DA40
const std::vector<Alarm>& AlarmSchedule::alarms() const noexcept
{
    return alarms_;
}

// uses-cert: stamp GOLD F639-F246-1E1B-78D3
std::expected<void, AlarmScheduleError> AlarmSchedule::add(const Alarm& alarm)
{
    if (alarms_.size() >= kMaxAlarms) {
        return std::unexpected(AlarmScheduleError::Full);
    }
    alarms_.push_back(alarm);
    return {};
}

// uses-cert: stamp GOLD 2542-1E77-51CB-A1C1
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

// uses-cert: stamp GOLD D8E9-9433-E337-5322
std::expected<void, AlarmScheduleError> AlarmSchedule::replaceAt(
    AlarmPosition position, const Alarm& alarm)
{
    if (position.value() >= alarms_.size()) {
        return std::unexpected(AlarmScheduleError::NotFound);
    }
    alarms_[position.value()] = alarm;
    return {};
}

// uses-cert: stamp GOLD 041E-0F40-B6D2-1D6D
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

// uses-cert: stamp GOLD A41A-13C0-CCAF-590C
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
