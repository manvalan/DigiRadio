// uses-cert: stamp-file GOLD 6A51-5C39-CC5B-F980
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

// uses-cert: stamp GOLD 94EE-C063-D084-ADC8
const std::vector<Station>& StationList::stations() const noexcept
{
    return stations_;
}

// uses-cert: stamp GOLD 5980-26A0-6053-DBAA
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

// uses-cert: stamp GOLD 5D3B-930D-B0A8-2575
bool StationList::holdsTarget(const Station& candidate) const
{
    return std::ranges::any_of(stations_, [&](const Station& saved) {
        return saved.sameTuneTarget(candidate);
    });
}

// uses-cert: stamp GOLD CB72-8CEC-30D0-6597
bool StationList::keyTaken(const Station& candidate) const
{
    const auto key = candidate.presetSlot();
    return key.has_value() &&
           std::ranges::any_of(stations_, [&](const Station& saved) {
               return saved.presetSlot() == key;
           });
}

// uses-cert: stamp GOLD E898-9926-3C1F-EEB7
std::expected<void, StationListError> StationList::removeAt(PresetIndex index)
{
    if (index.value() >= stations_.size()) {
        return std::unexpected(StationListError::NotFound);
    }
    stations_.erase(position(index.value()));
    return {};
}

// uses-cert: stamp GOLD 25B7-CAB8-F423-44EC
std::vector<Station>::iterator StationList::position(std::size_t index)
{
    return stations_.begin() + static_cast<std::ptrdiff_t>(index);
}

// uses-cert: stamp GOLD 6AA0-C0B0-3217-9899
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
