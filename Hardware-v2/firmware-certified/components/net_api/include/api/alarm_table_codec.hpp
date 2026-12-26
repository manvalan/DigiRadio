// uses-cert: stamp-file GOLD 3F50-6115-B513-8C10
/// @file
/// The alarm table of the app (v1) as JSON: the body of a PUT read into
/// rows, and the view of a GET written out.
#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "api/alarm_table_fault.hpp"
#include "api/local_minute.hpp"
#include "svc/alarm.hpp"
#include "svc/minute_unit.hpp"
#include "svc/station_position.hpp"

namespace api {

/// One row of the table as the app writes it, before its preset is
/// resolved against the station list. A TurnOff row has no preset and
/// keeps the default sound: the wire carries neither.
// uses-cert: stamp GOLD ED99-B509-12FB-D6A4
struct AlarmRow {
    /// "enabled".
    svc::AlarmState state{svc::AlarmState::Enabled};
    /// "action": on or off.
    svc::AlarmAction action{svc::AlarmAction::TurnOn};
    /// "hour", "minute" and "days".
    svc::AlarmTime time{};
    /// "preset": a position in /api/stations; none is an alarm without a
    /// station, which beeps.
    std::optional<svc::StationPosition> preset{};
    /// "volume_db", "duration_min" and "fade_in_s".
    svc::AlarmSound sound{};

    /// Equal when every value is equal.
    [[nodiscard]] bool operator==(const AlarmRow&) const = default;
};

/// What a PUT asks: the whole table, and the revision it was read at.
// uses-cert: stamp GOLD B1AB-3FFC-DA23-275C
struct AlarmTableChange {
    /// The rows, first to last; at most kMaxAlarms.
    std::vector<AlarmRow> rows;
    /// "revision", when the PUT names one.
    std::optional<std::int64_t> revision;
};

/// "next": the alarm that fires first.
// uses-cert: stamp GOLD 6D4B-0AE8-1812-547D
struct NextAlarmView {
    /// Position of its row in "alarms".
    std::size_t index;
    /// Whole minutes until it fires, 0 in its own minute.
    core::Delay<svc::minute> wait;
};

/// What a GET writes.
// uses-cert: stamp GOLD C239-F824-FCA6-D11D
struct AlarmTableView {
    /// The minute of Rome; nothing while the time is unknown.
    std::optional<LocalMinute> local;
    /// The revision of the table.
    std::int64_t revision;
    /// The alarm that fires first; nothing without the time or an enabled
    /// alarm.
    std::optional<NextAlarmView> next;
    /// The rows; a row whose station left the list has no preset.
    std::vector<AlarmRow> rows;
};

/// The JSON of /api/alarms. Pure: it reads only its arguments.
///
/// A row is {"enabled","action","hour","minute","days"} and, for an "on"
/// row only, {"source","preset","url","volume_db","duration_min",
/// "fade_in_s"}. An "off" row has no station and no sound: its other
/// members are read past, never checked, and never written back.
/// Missing members take the defaults of the contract: enabled true,
/// action on, days 0x7F, source preset, volume_db -20, duration_min 0,
/// fade_in_s 30. "hour" and "minute" are needed. A missing "preset" is
/// no station, not preset 0.
// uses-cert: stamp GOLD 8B78-E0E4-B998-4ED3
class AlarmTableCodec final {
public:
    /// The table of a PUT body {"alarms":[...],"revision":n}. Unreadable
    /// for a text that is not that object; TooMany past kMaxAlarms rows;
    /// WebNotAvailable for a "web" row; BadPreset for a preset beyond the
    /// room of the list; the AlarmError of a value out of its range, the
    /// volume being -60 to +12 dB in half decibels.
    [[nodiscard]] static std::expected<AlarmTableChange, AlarmTableFault>
    parse(std::string_view body);

    /// {"time_valid","local_time","revision","next","alarms"}; "next" only
    /// when there is one, "local_time" empty while the time is unknown.
    [[nodiscard]] static std::string render(const AlarmTableView& view);
};

}  // namespace api
