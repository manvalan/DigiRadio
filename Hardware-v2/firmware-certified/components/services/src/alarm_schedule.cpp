// uses-cert: stamp-file GOLD B75E-069C-C401-836B
/// @file
/// Changes of the alarm table and what fires when.

#include "svc/alarm_schedule.hpp"

#include <cstddef>
#include <expected>
#include <optional>
#include <vector>

namespace svc {

// uses-cert: stamp GOLD 8778-4FE6-7DB2-F98A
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

// uses-cert: stamp GOLD 46C9-175D-6645-8A07
const std::vector<AlarmEntry>& AlarmSchedule::entries() const noexcept
{
    return entries_;
}

// uses-cert: stamp GOLD 6999-2DCF-DDF6-AF58
AlarmId AlarmSchedule::nextId() const noexcept { return nextId_; }

// uses-cert: stamp GOLD 3998-23DF-B910-96D9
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

// uses-cert: stamp GOLD BD66-0931-A421-A332
std::expected<void, AlarmScheduleError> AlarmSchedule::remove(AlarmId id)
{
    const auto index = indexOf(id);
    if (!index) {
        return std::unexpected(AlarmScheduleError::NotFound);
    }
    entries_.erase(entries_.begin() + static_cast<std::ptrdiff_t>(*index));
    return {};
}

// uses-cert: stamp GOLD 736F-2A56-4961-496D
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

// uses-cert: stamp GOLD 44FA-8BDC-A90E-9825
std::optional<AlarmId> AlarmSchedule::due(LocalTime now) const
{
    for (const AlarmEntry& entry : entries_) {
        if (entry.alarm.timeUntil(now) == core::Delay<core::s>{0}) {
            return entry.id;
        }
    }
    return std::nullopt;
}

// uses-cert: stamp GOLD 2DBC-FF3C-6110-B047
std::optional<AlarmEntry> AlarmSchedule::next(LocalTime now) const
{
    std::optional<AlarmEntry> soonest;
    core::Delay<core::s> least = core::convertTo<core::s>(kOneWeek);
    for (const AlarmEntry& entry : entries_) {
        const auto until = entry.alarm.timeUntil(now);
        if (until && *until < least) {
            soonest.emplace(entry);
            least = *until;
        }
    }
    return soonest;
}

// uses-cert: stamp GOLD 3A5B-8E85-32B2-7529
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
