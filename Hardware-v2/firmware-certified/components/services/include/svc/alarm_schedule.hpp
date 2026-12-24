// uses-cert: stamp-file GOLD 7860-DBC4-A1AC-B778
/// @file
/// The ordered table of alarms.
#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <vector>

#include "svc/alarm.hpp"

namespace svc {

/// Why the table could not be changed.
enum class AlarmScheduleError : std::uint8_t { Full, NotFound };

/// The alarm that fires soonest.
// uses-cert: stamp GOLD 4581-8414-E953-DB99
struct NextAlarm {
    /// Position in the table.
    AlarmPosition position{AlarmPosition::fixed(0)};
    /// 0 is this very minute.
    core::Delay<core::s> fromNow{0};
};

/// At most kMaxAlarms alarms, in the order they were added.
// uses-cert: stamp GOLD 65E2-A705-32AA-A60F
class AlarmSchedule {
public:
    /// The alarms, first to last.
    [[nodiscard]] const std::vector<Alarm>& alarms() const noexcept;

    /// Appends an alarm at the end, or Full.
    [[nodiscard]] std::expected<void, AlarmScheduleError> add(
        const Alarm& alarm);

    /// Deletes the alarm at this position, or NotFound.
    [[nodiscard]] std::expected<void, AlarmScheduleError> removeAt(
        AlarmPosition position);

    /// Puts an alarm in place of the one at this position, or NotFound.
    [[nodiscard]] std::expected<void, AlarmScheduleError> replaceAt(
        AlarmPosition position, const Alarm& alarm);

    /// The first alarm that fires in this very minute. It answers the same
    /// for the whole minute: the caller remembers what it already served.
    [[nodiscard]] std::optional<AlarmPosition> due(LocalTime now) const;

    /// The soonest enabled alarm within a week, the first of equal ones.
    [[nodiscard]] std::optional<NextAlarm> next(LocalTime now) const;

private:
    std::vector<Alarm> alarms_;
};

}  // namespace svc
