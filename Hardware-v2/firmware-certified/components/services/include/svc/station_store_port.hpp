// uses-cert: stamp-file GOLD 1405-A415-DF89-74DE
/// @file
/// Port to the saved stations, used by the parts that show and change them.
#pragma once

#include <cstddef>
#include <expected>
#include <vector>

#include "svc/station_list.hpp"

namespace svc {

/// The saved stations. A change that returns success is durable.
// uses-cert: stamp GOLD BEA1-B578-C71B-5B34
class IStationStore {
public:
    /// Lets the concrete store release its resources.
    virtual ~IStationStore() = default;

    /// The stations, first to last.
    [[nodiscard]] virtual const std::vector<Station>& list() const = 0;

    /// Appends a station at the end.
    [[nodiscard]] virtual std::expected<void, StationListError> add(
        Station station) = 0;

    /// Deletes the station at this position.
    [[nodiscard]] virtual std::expected<void, StationListError> removeAt(
        std::size_t index) = 0;

    /// Moves a station from one position to another.
    [[nodiscard]] virtual std::expected<void, StationListError> reorder(
        std::size_t from, std::size_t to) = 0;
};

}  // namespace svc
