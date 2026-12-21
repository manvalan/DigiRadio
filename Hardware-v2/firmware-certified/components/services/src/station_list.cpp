// uses-cert: stamp-file GOLD 26FC-5F0A-D039-F08D
/// @file
/// Rules of the list of saved stations.

#include "svc/station_list.hpp"

#include <expected>
#include <utility>
#include <vector>

namespace svc {

// uses-cert: stamp GOLD 1EAE-D450-AD42-D73D
const std::vector<Station>& StationList::stations() const noexcept
{
    return stations_;
}

// uses-cert: stamp GOLD BF66-51DF-D50A-9C6F
std::expected<void, StationListError> StationList::add(Station station)
{
    stations_.push_back(std::move(station));
    return {};
}

}  // namespace svc
