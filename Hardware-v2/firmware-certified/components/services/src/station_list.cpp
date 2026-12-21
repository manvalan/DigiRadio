// uses-cert: stamp-file GOLD 0DA3-7F3B-8A86-F18B
/// @file
/// Rules of the list of saved stations.

#include "svc/station_list.hpp"

#include <algorithm>
#include <expected>
#include <utility>
#include <vector>

#include "svc/station_constants.hpp"

namespace svc {

// uses-cert: stamp GOLD EB9C-F386-16CC-087F
const std::vector<Station>& StationList::stations() const noexcept
{
    return stations_;
}

// uses-cert: stamp GOLD 712A-3DA5-0048-7132
std::expected<void, StationListError> StationList::add(Station station)
{
    if (stations_.size() >= kMaxStations) {
        return std::unexpected(StationListError::Full);
    }
    if (holdsTarget(station)) {
        return std::unexpected(StationListError::Duplicate);
    }
    stations_.push_back(std::move(station));
    return {};
}

// uses-cert: stamp GOLD 8D6D-E370-C919-E020
bool StationList::holdsTarget(const Station& candidate) const
{
    return std::ranges::any_of(stations_, [&](const Station& saved) {
        return saved.sameTuneTarget(candidate);
    });
}

}  // namespace svc
