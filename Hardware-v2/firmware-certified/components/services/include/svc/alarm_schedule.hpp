// uses-cert: stamp-file GOLD F9C2-FA89-42C4-01A8
/// @file
/// The ordered table of alarms.
#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <vector>

#include "svc/alarm.hpp"

namespace svc {

/// Why the table could not be changed.
enum class AlarmScheduleError : std::uint8_t { Full, NotFound };

/// At most kMaxAlarms alarms, in the order they were added.
// uses-cert: stamp GOLD 7252-30CB-1D58-971E
class AlarmSchedule {
public:
    /// The alarms, first to last.
    [[nodiscard]] const std::vector<Alarm>& alarms() const noexcept;

    /// Appends an alarm at the end, or Full.
    [[nodiscard]] std::expected<void, AlarmScheduleError> add(
        const Alarm& alarm);

    /// Deletes the alarm at this position, or NotFound.
    [[nodiscard]] std::expected<void, AlarmScheduleError> removeAt(
        std::size_t index);

    /// Puts an alarm in place of the one at this position, or NotFound.
    [[nodiscard]] std::expected<void, AlarmScheduleError> replaceAt(
        std::size_t index, const Alarm& alarm);

private:
    std::vector<Alarm> alarms_;
};

}  // namespace svc
