// uses-cert: stamp-file GOLD 6EF7-2E23-F797-C1B9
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

// uses-cert: stamp GOLD 0BDC-E5F1-AF02-C42E
const std::vector<Station>& StationList::stations() const noexcept
{
    return stations_;
}

// uses-cert: stamp GOLD 0048-3328-511A-560A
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

// uses-cert: stamp GOLD 8147-1F1C-B4B6-F5FA
bool StationList::holdsTarget(const Station& candidate) const
{
    return std::ranges::any_of(stations_, [&](const Station& saved) {
        return saved.sameTuneTarget(candidate);
    });
}

// uses-cert: stamp GOLD 40F1-6889-81C4-FFE8
bool StationList::keyTaken(const Station& candidate) const
{
    const auto key = candidate.presetSlot();
    return key.has_value() &&
           std::ranges::any_of(stations_, [&](const Station& saved) {
               return saved.presetSlot() == key;
           });
}

// uses-cert: stamp GOLD BF68-9B71-7DAB-B18D
std::expected<void, StationListError> StationList::removeAt(std::size_t index)
{
    if (index >= stations_.size()) {
        return std::unexpected(StationListError::NotFound);
    }
    stations_.erase(position(index));
    return {};
}

// uses-cert: stamp GOLD 3C6E-0A91-FA30-1712
std::vector<Station>::iterator StationList::position(std::size_t index)
{
    return stations_.begin() + static_cast<std::ptrdiff_t>(index);
}

}  // namespace svc
