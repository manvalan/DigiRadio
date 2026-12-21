// uses-cert: stamp-file GOLD 6B0B-38B1-9A0A-19B9
/// @file
/// Rules of the list of saved stations.

#include "svc/station_list.hpp"

#include <expected>
#include <utility>
#include <vector>

#include "svc/station_constants.hpp"

namespace svc {

// uses-cert: stamp GOLD 1EAE-D450-AD42-D73D
const std::vector<Station>& StationList::stations() const noexcept
{
    return stations_;
}

// uses-cert: stamp GOLD 4BC5-4463-00E5-DBE7
std::expected<void, StationListError> StationList::add(Station station)
{
    if (stations_.size() >= kMaxStations) {
        return std::unexpected(StationListError::Full);
    }
    stations_.push_back(std::move(station));
    return {};
}

}  // namespace svc
