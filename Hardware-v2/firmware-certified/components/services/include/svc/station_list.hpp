// uses-cert: stamp-file GOLD F617-1719-E143-C39B
/// @file
/// The ordered list of saved stations.
#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <vector>

#include "svc/preset_index.hpp"
#include "svc/station.hpp"

namespace svc {

/// Why the list could not be changed.
enum class StationListError : std::uint8_t {
    Full,
    Duplicate,
    SlotInUse,
    NotFound,
    PersistFailed,
    /// The confirmation text of a reset is wrong.
    NotConfirmed,
    /// The saved list is not unreadable, so it must not be reset.
    NotUnreadable
};

/// Saved stations in the order chosen by the listener.
// uses-cert: stamp GOLD DE0E-787D-2AB7-320E
class StationList {
public:
    /// The stations, first to last.
    [[nodiscard]] const std::vector<Station>& stations() const noexcept;

    /// Append a station at the end.
    [[nodiscard]] std::expected<void, StationListError> add(Station station);

    /// Delete the station at this position, or NotFound.
    [[nodiscard]] std::expected<void, StationListError> removeAt(
        PresetIndex index);

    /// Move a station from one position to another, or NotFound.
    [[nodiscard]] std::expected<void, StationListError> reorder(
        PresetIndex from, PresetIndex to);

private:
    [[nodiscard]] bool holdsTarget(const Station& candidate) const;
    [[nodiscard]] bool keyTaken(const Station& candidate) const;
    [[nodiscard]] std::vector<Station>::iterator position(std::size_t index);

    std::vector<Station> stations_;
};

}  // namespace svc
