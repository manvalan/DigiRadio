// uses-cert: stamp-file GOLD A343-526D-3860-1766
/// @file
/// Changes of the alarm table and what fires when.

#include "svc/alarm_schedule.hpp"

#include <cstddef>
#include <expected>
#include <optional>
#include <vector>

namespace svc {

// uses-cert: stamp GOLD 2408-C727-8499-84F2
std::expected<AlarmSchedule, AlarmScheduleError> AlarmSchedule::restore(
    std::span<const AlarmEntry> entries, AlarmId nextId)
{
    if (entries.size() > kMaxAlarms) {
        return std::unexpected(AlarmScheduleError::Corrupt);
    }
    AlarmSchedule schedule;
    schedule.nextId_ = nextId;
    for (const AlarmEntry& entry : entries) {
        if (entry.id >= nextId || schedule.indexOf(entry.id)) {
            return std::unexpected(AlarmScheduleError::Corrupt);
        }
        schedule.entries_.push_back(entry);
    }
    return schedule;
}

// uses-cert: stamp GOLD 0A4D-F346-17F1-B15A
const std::vector<AlarmEntry>& AlarmSchedule::entries() const noexcept
{
    return entries_;
}

// uses-cert: stamp GOLD 978E-BA6A-3E08-31B3
AlarmId AlarmSchedule::nextId() const noexcept { return nextId_; }

// uses-cert: stamp GOLD 8CB0-F2DE-1D2E-D98C
std::expected<void, AlarmScheduleError> AlarmSchedule::add(
    const Alarm& alarm)
{
    // The last identity is never given: nextId could not be above it.
    if (entries_.size() >= kMaxAlarms || nextId_.value() == kLastAlarmId) {
        return std::unexpected(AlarmScheduleError::Full);
    }
    entries_.push_back({nextId_, alarm});
    nextId_ = *AlarmId::make(nextId_.value() + 1);
    return {};
}

// uses-cert: stamp GOLD 434A-925B-0B02-1E0F
std::expected<void, AlarmScheduleError> AlarmSchedule::remove(AlarmId id)
{
    const auto index = indexOf(id);
    if (!index) {
        return std::unexpected(AlarmScheduleError::NotFound);
    }
    entries_.erase(entries_.begin() + static_cast<std::ptrdiff_t>(*index));
    return {};
}

// uses-cert: stamp GOLD C8A0-A91D-7388-FDD7
std::expected<void, AlarmScheduleError> AlarmSchedule::replace(
    AlarmId id, const Alarm& alarm)
{
    const auto index = indexOf(id);
    if (!index) {
        return std::unexpected(AlarmScheduleError::NotFound);
    }
    entries_[*index].alarm = alarm;
    return {};
}

// uses-cert: stamp GOLD 5448-15D5-70F7-5305
std::optional<AlarmEntry> AlarmSchedule::next(
    const LocalStamp& now) const
{
    std::optional<AlarmEntry> soonest;
    core::Delay<core::s> least = core::convertTo<core::s>(kOneWeek);
    for (const AlarmEntry& entry : entries_) {
        const auto until = entry.alarm.timeUntil(now.time());
        if (until && *until < least) {
            soonest.emplace(entry);
            least = *until;
        }
    }
    return soonest;
}

// uses-cert: stamp GOLD 0A52-21BA-876B-D236
std::optional<std::size_t> AlarmSchedule::indexOf(AlarmId id) const
{
    for (std::size_t index = 0; index < entries_.size(); ++index) {
        if (entries_[index].id == id) {
            return index;
        }
    }
    return std::nullopt;
}

}  // namespace svc
