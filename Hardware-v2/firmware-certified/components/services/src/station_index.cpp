// uses-cert: stamp-file GOLD A853-CD8B-E26D-C28C
/// @file
/// The position of a station and what it tunes.
#include "svc/station_index.hpp"

#include <algorithm>
#include <iterator>

#include "svc/station_constants.hpp"

namespace svc {

// uses-cert: stamp GOLD 5CEA-9DD9-E0C1-7D99
std::expected<StationPosition, AlarmTableError> StationPosition::make(
    std::size_t index) noexcept
{
    if (index >= kMaxStations) {
        return std::unexpected(AlarmTableError::BadPreset);
    }
    return StationPosition{index};
}

// uses-cert: stamp GOLD 5589-C45B-8FED-2893
std::size_t StationPosition::index() const noexcept
{
    return index_;
}

// uses-cert: stamp GOLD 43C1-5908-4491-0434
StationPosition::StationPosition(std::size_t index) noexcept : index_(index)
{
}

// uses-cert: stamp GOLD 8BFB-989C-BD66-F5C7
std::expected<TuneTarget, AlarmTableError> StationIndex::targetAt(
    std::span<const Station> stations, StationPosition position)
{
    if (position.index() >= stations.size()) {
        return std::unexpected(AlarmTableError::BadPreset);
    }
    return stations[position.index()].tuneTarget();
}

// uses-cert: stamp GOLD D2C1-0C9B-7185-3AAC
std::optional<StationPosition> StationIndex::positionOf(
    std::span<const Station> stations, const TuneTarget& target)
{
    const auto found = std::ranges::find_if(
        stations, [&target](const Station& station) {
            return station.tuneTarget() == target;
        });
    if (found == stations.end()) {
        return std::nullopt;
    }
    const auto position = StationPosition::make(
        static_cast<std::size_t>(std::distance(stations.begin(), found)));
    if (!position) {
        return std::nullopt;
    }
    return *position;
}

}  // namespace svc
