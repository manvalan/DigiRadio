// uses-cert: stamp-file GOLD 9F88-751D-C8A9-0657
/// @file
/// Changes of the alarm table and what fires when.

#include "svc/alarm_schedule.hpp"

#include <algorithm>
#include <cstddef>
#include <expected>
#include <optional>
#include <vector>

namespace svc {

// uses-cert: stamp GOLD 6825-3982-9F1B-E0D9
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

// uses-cert: stamp GOLD B72F-7100-ACEB-A2CB
const std::vector<AlarmEntry>& AlarmSchedule::entries() const noexcept
{
    return entries_;
}

// uses-cert: stamp GOLD 982F-5D49-DC8D-E30F
AlarmId AlarmSchedule::nextId() const noexcept { return nextId_; }

// uses-cert: stamp GOLD A3E5-2B32-7525-C917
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

// uses-cert: stamp GOLD 8BA0-85E1-941B-E596
std::expected<void, AlarmScheduleError> AlarmSchedule::remove(AlarmId id)
{
    const auto index = indexOf(id);
    if (!index) {
        return std::unexpected(AlarmScheduleError::NotFound);
    }
    entries_.erase(entries_.begin() + static_cast<std::ptrdiff_t>(*index));
    return {};
}

// uses-cert: stamp GOLD 8C15-EC1A-E60D-5302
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

// uses-cert: stamp GOLD 03AF-06CE-8F3C-A2DB
std::expected<AlarmSchedule, AlarmScheduleError> AlarmSchedule::replaceAll(
    std::span<const Alarm> alarms) const
{
    if (alarms.size() > kMaxAlarms) {
        return std::unexpected(AlarmScheduleError::Full);
    }
    AlarmSchedule table;
    table.nextId_ = nextId_;
    std::vector<AlarmEntry> unmatched = entries_;
    for (const Alarm& alarm : alarms) {
        if (const auto kept = table.keepOrAdd(alarm, unmatched); !kept) {
            return std::unexpected(kept.error());
        }
    }
    return table;
}

// uses-cert: stamp GOLD F746-E2B8-D595-E62C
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

// uses-cert: stamp GOLD B182-840E-7C8F-C94D
std::expected<void, AlarmScheduleError> AlarmSchedule::keepOrAdd(
    const Alarm& alarm, std::vector<AlarmEntry>& unmatched)
{
    const auto same = std::ranges::find(unmatched, alarm, &AlarmEntry::alarm);
    if (same == unmatched.end()) {
        return add(alarm);
    }
    entries_.push_back(*same);
    unmatched.erase(same);
    return {};
}

// uses-cert: stamp GOLD C32B-F04F-18B1-5792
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
