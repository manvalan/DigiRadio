// uses-cert: stamp-file GOLD BC96-71C5-DD91-3B07
/// @file
/// Which alarms fire now, each at most once for each local minute.
#pragma once

#include <optional>
#include <vector>

#include "svc/alarm_journal.hpp"
#include "svc/alarm_local_time.hpp"
#include "svc/alarm_schedule.hpp"

namespace svc {

/// An alarm that fires.
// uses-cert: stamp GOLD 59D7-14DC-9395-D0AF
struct DueAlarm {
    /// Its row of the table.
    AlarmEntry entry;
    /// The minute it fires for: the current one, or one jumped over.
    LocalMinute minute;
};

/// Watches the local time go by. A forward jump of at most
/// kAlarmMaxLocalGap, as at the start of summer time, keeps the alarms of
/// the minutes jumped over; minutes lived twice do not fire twice, as long
/// as the caller records in the journal what it serves. Each turn: advance,
/// then due.
// uses-cert: stamp GOLD 45BA-B6E6-12F4-18DD
class AlarmTrigger {
public:
    /// Moves to now. The minutes to look at are those since the last call,
    /// the current one included; only the current one on the first call,
    /// after a longer jump or after a step back.
    void advance(const LocalStamp& now) noexcept;

    /// The enabled alarms of those minutes that the journal has not seen;
    /// each once, for its latest minute, in the order of the table. None
    /// before the first advance.
    [[nodiscard]] std::vector<DueAlarm> due(const AlarmSchedule& schedule,
                                            const AlarmJournal& journal) const;

    /// Forgets the time, for when it cannot be trusted.
    void forget() noexcept;

private:
    /// The first and the latest minute to look at.
    // uses-cert: stamp GOLD 9A19-712E-117F-4F44
    struct Window {
        LocalMinute first;
        LocalMinute last;
    };

    std::optional<Window> window_;
};

}  // namespace svc
