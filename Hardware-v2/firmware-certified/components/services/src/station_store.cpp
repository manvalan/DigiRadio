// uses-cert: stamp-file GOLD 669C-816E-52AE-DED4
/// @file
/// Loading and saving of the station list.

#include "svc/station_store.hpp"

#include <expected>
#include <vector>

#include "svc/station_constants.hpp"

namespace svc {

// uses-cert: stamp GOLD 991F-2941-502A-0414
StationStore::StationStore(IKeyValueStore& store) : store_(store) {}

// uses-cert: stamp GOLD 935D-5F17-7594-54C5
std::expected<void, StationLoadError> StationStore::load()
{
    list_ = StationList{};
    const auto stored = store_.read(kStationsKey);
    return {};
}

// uses-cert: stamp GOLD 4AB9-339E-DCE9-8F84
const std::vector<Station>& StationStore::list() const
{
    return list_.stations();
}

}  // namespace svc
