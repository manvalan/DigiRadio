// uses-cert: stamp-file GOLD 4DFA-9FB2-88BC-7B78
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

/// At most kMaxAlarms alarms, in the order they were added.
// uses-cert: stamp GOLD A9C9-EB65-8602-5B63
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

    /// The first alarm that fires in this very minute. It answers the same
    /// for the whole minute: the caller remembers what it already served.
    [[nodiscard]] std::optional<std::size_t> due(LocalTime now) const;

private:
    std::vector<Alarm> alarms_;
};

}  // namespace svc
