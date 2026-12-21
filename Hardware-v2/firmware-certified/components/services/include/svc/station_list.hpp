// uses-cert: stamp-file GOLD E98D-09A9-F329-A9CA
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
// uses-cert: stamp GOLD 2796-AD40-7064-39D6
class StationList {
public:
    /// The stations, first to last.
    [[nodiscard]] const std::vector<Station>& stations() const noexcept;

    /// Append a station at the end.
    [[nodiscard]] std::expected<void, StationListError> add(Station station);

private:
    [[nodiscard]] bool holdsTarget(const Station& candidate) const;

    std::vector<Station> stations_;
};

}  // namespace svc
