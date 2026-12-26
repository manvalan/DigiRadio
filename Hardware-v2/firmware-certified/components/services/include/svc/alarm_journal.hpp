// uses-cert: stamp-file GOLD 5C9A-60E6-67C4-C6E8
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

/// How a firing ended, or how far it got. The journal stores the number
/// and the app reads it: a value never changes, new ones go at the end.
enum class AlarmOutcome : std::uint8_t {
    /// Recorded before acting, so a panic in the alarm does not ring it again.
    Triggered,
    /// The wake sequence is done: the sound is on and the ramp begins.
    Started,
    /// It rang for its whole duration and was closed.
    Completed,
    /// A person stopped it with the stop of the alarm.
    Stopped,
    /// A person's command took the sound: ramp and duration are cancelled.
    TakenOver,
    /// A switch-off alarm fired: it closed what rang and asked for standby.
    TurnedOff,
    /// Another alarm fired while this one rang, or fired ahead of it in
    /// the same minute, being earlier in the table.
    Superseded,
    /// Tried, but powering the analog domain was refused.
    AnalogOff,
    /// The analog supply was asked to power on and did not.
    SupplyFailed,
    /// A command to the DSP (volume, source or standby) was refused or
    /// failed.
    AudioFailed,
    /// Neither the station nor the beep could be played.
    TuneFailed,
    /// The wake sequence ran out of time, DSP download wait included.
    Timeout,
    /// The station did not play: the beep rang in its place.
    BeepFallback,
    /// The station of the alarm is no longer stored: it goes to the beep.
    /// Recorded instead of BeepFallback when the station is missing, so one
    /// event has one outcome.
    StationGone,
    /// Not rung: an update, a busy flash or a restart at its time.
    SkippedBusy,
    /// Not tried: the radio was off, on battery or off by key on battery;
    /// written at the next start, from asleepSince.
    MissedOff,
    /// Not rung: the volume to wake with is not known.
    VolumeUnknown,
    /// ListenStarter::wake refused the wake.
    WakeRefused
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
