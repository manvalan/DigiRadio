// uses-cert: stamp-file GOLD CCF1-75C3-1771-D8A6
/// @file
/// The ordered list of saved stations.
#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <vector>

#include "svc/station.hpp"

namespace svc {

/// Why the list could not be changed.
enum class StationListError : std::uint8_t {
    Full,
    Duplicate,
    SlotInUse,
    NotFound,
    PersistFailed
};

/// Saved stations in the order chosen by the listener.
// uses-cert: stamp GOLD EADE-B27B-183C-A13F
class StationList {
public:
    /// The stations, first to last.
    [[nodiscard]] const std::vector<Station>& stations() const noexcept;

    /// Append a station at the end.
    [[nodiscard]] std::expected<void, StationListError> add(Station station);

    /// Delete the station at this position, or NotFound.
    [[nodiscard]] std::expected<void, StationListError> removeAt(
        std::size_t index);

private:
    [[nodiscard]] bool holdsTarget(const Station& candidate) const;
    [[nodiscard]] bool keyTaken(const Station& candidate) const;
    [[nodiscard]] std::vector<Station>::iterator position(std::size_t index);

    std::vector<Station> stations_;
};

}  // namespace svc
