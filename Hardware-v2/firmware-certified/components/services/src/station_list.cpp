// uses-cert: stamp-file GOLD 0A91-B199-5DA8-D987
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

// uses-cert: stamp GOLD BBD9-E1BC-8AF6-D105
const std::vector<Station>& StationList::stations() const noexcept
{
    return stations_;
}

// uses-cert: stamp GOLD A92E-90F4-9EDF-ACA6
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

// uses-cert: stamp GOLD FE5B-4972-E3CA-A3CA
bool StationList::holdsTarget(const Station& candidate) const
{
    return std::ranges::any_of(stations_, [&](const Station& saved) {
        return saved.sameTuneTarget(candidate);
    });
}

// uses-cert: stamp GOLD 02ED-5553-6CD1-967F
bool StationList::keyTaken(const Station& candidate) const
{
    const auto key = candidate.presetSlot();
    return key.has_value() &&
           std::ranges::any_of(stations_, [&](const Station& saved) {
               return saved.presetSlot() == key;
           });
}

// uses-cert: stamp GOLD 678C-0B5C-57ED-CCDA
std::expected<void, StationListError> StationList::removeAt(PresetIndex index)
{
    if (index.value() >= stations_.size()) {
        return std::unexpected(StationListError::NotFound);
    }
    stations_.erase(position(index.value()));
    return {};
}

// uses-cert: stamp GOLD B003-4D52-0172-153F
std::vector<Station>::iterator StationList::position(std::size_t index)
{
    return stations_.begin() + static_cast<std::ptrdiff_t>(index);
}

// uses-cert: stamp GOLD 044C-3D58-4113-8A51
std::expected<void, StationListError> StationList::reorder(PresetIndex from,
                                                           PresetIndex to)
{
    if (from.value() >= stations_.size() || to.value() >= stations_.size()) {
        return std::unexpected(StationListError::NotFound);
    }
    Station moved = std::move(stations_[from.value()]);
    stations_.erase(position(from.value()));
    stations_.insert(position(to.value()), std::move(moved));
    return {};
}

}  // namespace svc
