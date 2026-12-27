// uses-cert: stamp-file GOLD E964-6416-032B-8187
/// @file
/// The minutes that went by and what fired in them.

#include "svc/alarm_trigger.hpp"

#include <optional>
#include <vector>

#include "svc/alarm_constants.hpp"

namespace svc {

namespace {

/// Whether the alarm is set for that minute.
// uses-cert: stamp GOLD 9A7A-5654-FF99-94AF
bool isSetFor(const Alarm& alarm, LocalMinute at) noexcept
{
    const LocalTime time = localStampOf(at).time();
    const AlarmTime& set = alarm.spec().time;
    return alarm.occursOn(time.weekday) == AlarmOccursOn::Yes &&
           set.hour == time.hour && set.minute == time.minute;
}

/// The latest minute from first to last that the enabled alarm is set for.
// uses-cert: stamp GOLD D5DD-56D7-6D04-1BC8
std::optional<LocalMinute> latestFiring(const Alarm& alarm,
                                        LocalMinute first, LocalMinute last)
{
    if (alarm.spec().state == AlarmState::Disabled) {
        return std::nullopt;
    }
    constexpr core::Delay<minute> kStep{1};
    for (LocalMinute at = last; at >= first; at = at - kStep) {
        if (isSetFor(alarm, at)) {
            return at;
        }
    }
    return std::nullopt;
}

}  // namespace

// uses-cert: stamp GOLD 672C-B786-3B84-D969
void AlarmTrigger::advance(const LocalStamp& now) noexcept
{
    constexpr core::Delay<minute> kStep{1};
    const LocalMinute current = localMinuteOf(now);
    LocalMinute first = current;
    if (window_ && window_->last < current &&
        core::convertTo<core::s>(current - window_->last) <=
            kAlarmMaxLocalGap) {
        first = window_->last + kStep;
    }
    window_ = Window{first, current};
}

// uses-cert: stamp GOLD 0CC9-FFA6-9135-C87E
std::vector<DueAlarm> AlarmTrigger::due(const AlarmSchedule& schedule,
                                        const AlarmJournal& journal) const
{
    std::vector<DueAlarm> due;
    if (!window_) {
        return due;
    }
    for (const AlarmEntry& entry : schedule.entries()) {
        const auto at =
            latestFiring(entry.alarm, window_->first, window_->last);
        if (at && journal.seen(entry.id, *at) == JournalSeen::No) {
            due.push_back({entry, *at});
        }
    }
    return due;
}

// uses-cert: stamp GOLD B663-9573-B025-1DF2
void AlarmTrigger::forget() noexcept { window_.reset(); }

}  // namespace svc
