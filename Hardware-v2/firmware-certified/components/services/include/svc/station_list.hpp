// uses-cert: stamp-file GOLD 4829-0B39-8CF4-96BD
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
// uses-cert: stamp GOLD A608-D495-0BC8-B4C1
class StationList {
public:
    /// The stations, first to last.
    [[nodiscard]] const std::vector<Station>& stations() const noexcept;

    /// Append a station at the end.
    [[nodiscard]] std::expected<void, StationListError> add(Station station);

private:
    [[nodiscard]] bool holdsTarget(const Station& candidate) const;
    [[nodiscard]] bool keyTaken(const Station& candidate) const;

    std::vector<Station> stations_;
};

}  // namespace svc
