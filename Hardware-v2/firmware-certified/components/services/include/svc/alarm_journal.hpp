// uses-cert: stamp-file GOLD 4618-58D4-0002-52BA
/// @file
/// When each alarm last fired and how it ended.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>

#include "svc/alarm_constants.hpp"
#include "svc/alarm_local_time.hpp"
#include "svc/alarm_types.hpp"

namespace svc {

/// How a firing ended, or how far it got.
enum class AlarmOutcome : std::uint8_t {
    Triggered,
    Started,
    Completed,
    Stopped,
    TakenOver,
    TurnedOff,
    Superseded,
    AnalogOff,
    SupplyFailed,
    AudioFailed,
    TuneFailed,
    Timeout,
    BeepFallback,
    StationGone,
    /// Not rung: an update or a busy flash at its time.
    SkippedBusy
};

/// Whether the journal holds that firing.
enum class JournalSeen : std::uint8_t { Yes, No };

/// The last firing of one alarm.
// uses-cert: stamp GOLD DABD-FEE9-0BF0-8910
struct JournalEntry {
    /// The alarm.
    AlarmId id;
    /// The minute it fired for.
    LocalMinute minute;
    /// How it went.
    AlarmOutcome outcome;
};

/// The last firing of at most kMaxAlarms alarms.
// uses-cert: stamp GOLD E0C9-8216-E590-F9C3
class AlarmJournal {
public:
    /// One place for each alarm; an empty one holds nothing.
    using Entries = std::array<std::optional<JournalEntry>, kMaxAlarms>;

    /// Keeps the entry in place of the one of the same alarm. A full
    /// journal drops its oldest entry for a new alarm.
    void record(const JournalEntry& entry) noexcept;

    /// Whether the last firing of the alarm is that minute.
    [[nodiscard]] JournalSeen seen(AlarmId id,
                                   LocalMinute minute) const noexcept;

    /// The entry with the latest minute, or none.
    [[nodiscard]] std::optional<JournalEntry> latest() const noexcept;

    /// All the places.
    [[nodiscard]] const Entries& entries() const noexcept;

private:
    [[nodiscard]] std::size_t placeFor(AlarmId id) const noexcept;

    Entries entries_{};
};

}  // namespace svc
