// uses-cert: stamp-file GOLD 5EFE-660E-FB0C-621F
/// @file
/// Port to the saved stations, used by the parts that show and change them.
#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <vector>

#include "svc/station_list.hpp"

namespace svc {

/// What is known of the saved list.
enum class StationListCondition : std::uint8_t {
    /// Not read yet, or the read failed: a later load may succeed.
    NotLoaded,
    /// The list in memory is the saved one.
    Loaded,
    /// The saved bytes are damaged or of an unknown version.
    Unreadable,
};

/// The saved stations. A change that returns success is durable.
// uses-cert: stamp GOLD C40B-B8E3-66A5-87D9
class IStationStore {
public:
    /// Lets the concrete store release its resources.
    virtual ~IStationStore() = default;

    /// What is known of the saved list. Unless it is Loaded, list() is empty
    /// and every change is refused.
    [[nodiscard]] virtual StationListCondition condition() const = 0;

    /// True once the saved list has been read.
    // uses-cert: stamp GOLD 9B9F-35DA-261D-E72A
    [[nodiscard]] virtual bool loaded() const
    {
        return condition() == StationListCondition::Loaded;
    }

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
