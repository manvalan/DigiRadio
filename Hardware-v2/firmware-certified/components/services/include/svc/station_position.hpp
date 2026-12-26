// uses-cert: stamp-file GOLD B4AB-DA21-2D6C-DCAE
/// @file
/// A position in the list of the saved stations.
#pragma once

#include <cstddef>
#include <expected>

#include "svc/alarm_table_error.hpp"

namespace svc {

/// The index of a station in the list of /api/stations, as the app names
/// the station of an alarm: 0 to kMaxStations - 1.
// uses-cert: stamp GOLD A1CF-6B14-7ED7-843D
class StationPosition {
public:
    /// The position, or BadPreset past the room of the list. Pure.
    [[nodiscard]] static std::expected<StationPosition, AlarmTableError>
    make(std::size_t index) noexcept;

    /// The index, from 0.
    [[nodiscard]] std::size_t index() const noexcept;

    [[nodiscard]] bool operator==(const StationPosition&) const = default;

private:
    explicit StationPosition(std::size_t index) noexcept;

    std::size_t index_;
};

}  // namespace svc
