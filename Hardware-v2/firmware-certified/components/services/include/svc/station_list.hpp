// uses-cert: stamp-file GOLD 0F65-A7FB-BF0B-3CCA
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
// uses-cert: stamp GOLD ED2B-C716-75CD-8D07
class StationList {
public:
    /// The stations, first to last.
    [[nodiscard]] const std::vector<Station>& stations() const noexcept;

    /// Append a station at the end.
    [[nodiscard]] std::expected<void, StationListError> add(Station station);

private:
    std::vector<Station> stations_;
};

}  // namespace svc
