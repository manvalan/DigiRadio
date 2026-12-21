// uses-cert: stamp-file GOLD 398F-382D-1C99-0309
/// @file
/// Rules of the list of saved stations.

#include "svc/station_list.hpp"

#include <algorithm>
#include <expected>
#include <utility>
#include <vector>

#include "svc/station_constants.hpp"

namespace svc {

// uses-cert: stamp GOLD 41E3-B61C-B8C3-AB2C
const std::vector<Station>& StationList::stations() const noexcept
{
    return stations_;
}

// uses-cert: stamp GOLD 33D2-E067-C179-FF63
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

// uses-cert: stamp GOLD A449-B11F-68F3-0354
bool StationList::holdsTarget(const Station& candidate) const
{
    return std::ranges::any_of(stations_, [&](const Station& saved) {
        return saved.sameTuneTarget(candidate);
    });
}

// uses-cert: stamp GOLD 048E-43EE-8CD6-9DD6
bool StationList::keyTaken(const Station& candidate) const
{
    const auto key = candidate.presetSlot();
    return key.has_value() &&
           std::ranges::any_of(stations_, [&](const Station& saved) {
               return saved.presetSlot() == key;
           });
}

}  // namespace svc
