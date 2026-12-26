// uses-cert: stamp-file GOLD E0C4-648A-FB44-D620
/// @file
/// From the position of a station in the list to what it tunes, and back.
#pragma once

#include <expected>
#include <optional>
#include <span>

#include "svc/alarm_table_error.hpp"
#include "svc/station.hpp"
#include "svc/station_position.hpp"

namespace svc {

/// The bridge between the preset of the app, a position in the station
/// list, and the TuneTarget an alarm keeps. An alarm keeps the target, not
/// the position, so a reorder of the list does not change its station; its
/// position is looked up again on every read. Pure: reads only the list.
// uses-cert: stamp GOLD 0F1E-D23D-2CC4-E338
class StationIndex final {
public:
    /// What the station at the position tunes, or BadPreset when the list
    /// is shorter.
    [[nodiscard]] static std::expected<TuneTarget, AlarmTableError> targetAt(
        std::span<const Station> stations, StationPosition position);

    /// The position of the first station that tunes the target, or nothing
    /// when none does any longer.
    [[nodiscard]] static std::optional<StationPosition> positionOf(
        std::span<const Station> stations, const TuneTarget& target);
};

}  // namespace svc
