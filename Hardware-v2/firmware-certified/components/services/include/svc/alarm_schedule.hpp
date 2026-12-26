// uses-cert: stamp-file GOLD 6013-81C4-824C-84CA
/// @file
/// The ordered table of alarms.
#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <vector>

#include "svc/alarm.hpp"

namespace svc {

/// Why the table could not be changed or rebuilt.
enum class AlarmScheduleError : std::uint8_t { Full, NotFound, Corrupt };

/// One row of the table.
// uses-cert: stamp GOLD 138C-0754-D7CE-D609
struct AlarmEntry {
    /// Given by the table; it stays with the alarm and is never reused.
    AlarmId id;
    /// The alarm.
    Alarm alarm;
};

/// At most kMaxAlarms alarms, in the order they were added, each with its
/// identity.
// uses-cert: stamp GOLD F330-7A49-4205-76DE
class AlarmSchedule {
public:
    /// The table with these rows, or Corrupt when there are too many, two
    /// have the same identity or one is not below nextId.
    [[nodiscard]] static std::expected<AlarmSchedule, AlarmScheduleError>
    restore(std::span<const AlarmEntry> entries, AlarmId nextId);

    /// The rows, first to last.
    [[nodiscard]] const std::vector<AlarmEntry>& entries() const noexcept;

    /// The identity the next added alarm gets; above those of all rows.
    [[nodiscard]] AlarmId nextId() const noexcept;

    /// Appends an alarm at the end with a new identity, the one nextId
    /// told before, or Full.
    [[nodiscard]] std::expected<void, AlarmScheduleError> add(
        const Alarm& alarm);

    /// Deletes the alarm with this identity, or NotFound.
    [[nodiscard]] std::expected<void, AlarmScheduleError> remove(AlarmId id);

    /// Puts an alarm in place of the one with this identity, which it
    /// keeps, or NotFound.
    [[nodiscard]] std::expected<void, AlarmScheduleError> replace(
        AlarmId id, const Alarm& alarm);

    /// The first alarm that fires in this very minute. It answers the same
    /// for the whole minute: the caller remembers what it already served.
    [[nodiscard]] std::optional<AlarmId> due(LocalTime now) const;

    /// The soonest enabled alarm within a week, the first of equal ones.
    [[nodiscard]] std::optional<AlarmEntry> next(LocalTime now) const;

private:
    [[nodiscard]] std::optional<std::size_t> indexOf(AlarmId id) const;

    std::vector<AlarmEntry> entries_;
    AlarmId nextId_{AlarmId::fixed(kFirstAlarmId)};
};

}  // namespace svc
