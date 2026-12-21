// uses-cert: stamp-file GOLD DFA6-E520-3037-7EE4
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
// uses-cert: stamp GOLD E5A9-1CE6-4B88-C8CD
class AlarmSchedule {
public:
    /// The alarms, first to last.
    [[nodiscard]] const std::vector<Alarm>& alarms() const noexcept;

    /// Appends an alarm at the end, or Full.
    [[nodiscard]] std::expected<void, AlarmScheduleError> add(
        const Alarm& alarm);

private:
    std::vector<Alarm> alarms_;
};

}  // namespace svc
