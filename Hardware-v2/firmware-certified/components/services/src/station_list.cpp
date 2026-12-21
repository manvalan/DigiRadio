// uses-cert: stamp-file GOLD 7F6E-ACE9-632A-BF77
/// @file
/// Rules of the list of saved stations.

#include "svc/station_list.hpp"

#include <algorithm>
#include <cstddef>
#include <expected>
#include <utility>
#include <vector>

#include "svc/station_constants.hpp"

namespace svc {

// uses-cert: stamp GOLD C122-FD74-1B5A-4039
const std::vector<Station>& StationList::stations() const noexcept
{
    return stations_;
}

// uses-cert: stamp GOLD E2EF-24AA-F763-20A8
std::expected<void, StationListError> StationList::add(Station station)
{
    if (stations_.size() >= kMaxStations) {
        return std::unexpected(StationListError::Full);
    }
    if (holdsTarget(station)) {
        return std::unexpected(StationListError::Duplicate);
    }
    if (keyTaken(station)) {
        return std::unexpected(StationListError::SlotInUse);
    }
    stations_.push_back(std::move(station));
    return {};
}

// uses-cert: stamp GOLD 78E2-FDC5-03BF-50DD
bool StationList::holdsTarget(const Station& candidate) const
{
    return std::ranges::any_of(stations_, [&](const Station& saved) {
        return saved.sameTuneTarget(candidate);
    });
}

// uses-cert: stamp GOLD 521D-690A-955F-C83D
bool StationList::keyTaken(const Station& candidate) const
{
    const auto key = candidate.presetSlot();
    return key.has_value() &&
           std::ranges::any_of(stations_, [&](const Station& saved) {
               return saved.presetSlot() == key;
           });
}

// uses-cert: stamp GOLD F266-F78D-FBB3-9B33
std::expected<void, StationListError> StationList::removeAt(std::size_t index)
{
    if (index >= stations_.size()) {
        return std::unexpected(StationListError::NotFound);
    }
    stations_.erase(position(index));
    return {};
}

// uses-cert: stamp GOLD 6EA7-752D-2899-980A
std::vector<Station>::iterator StationList::position(std::size_t index)
{
    return stations_.begin() + static_cast<std::ptrdiff_t>(index);
}

// uses-cert: stamp GOLD F183-AFD6-679A-E851
std::expected<void, StationListError> StationList::reorder(std::size_t from,
                                                           std::size_t to)
{
    if (from >= stations_.size() || to >= stations_.size()) {
        return std::unexpected(StationListError::NotFound);
    }
    Station moved = std::move(stations_[from]);
    stations_.erase(position(from));
    stations_.insert(position(to), std::move(moved));
    return {};
}

}  // namespace svc
