// uses-cert: stamp-file GOLD CF7E-F4D0-6D3B-8884
/// @file
/// Loading and saving of the station list.

#include "svc/station_store.hpp"

#include <expected>
#include <utility>
#include <vector>

#include "svc/station_blob_codec.hpp"
#include "svc/station_constants.hpp"

namespace svc {

// uses-cert: stamp GOLD 991F-2941-502A-0414
StationStore::StationStore(IKeyValueStore& store) : store_(store) {}

// uses-cert: stamp GOLD BF8C-6E20-D7C9-6393
std::expected<void, StationLoadError> StationStore::load()
{
    list_ = StationList{};
    const auto stored = store_.read(kStationsKey);
    if (!stored) {
        return std::unexpected(StationLoadError::ReadFailed);
    }
    if (!stored->has_value()) {
        return {};
    }
    auto decoded = StationBlobCodec::decode(**stored);
    if (!decoded) {
        return std::unexpected(StationLoadError::Corrupt);
    }
    list_ = std::move(*decoded);
    return {};
}

// uses-cert: stamp GOLD 4AB9-339E-DCE9-8F84
const std::vector<Station>& StationStore::list() const
{
    return list_.stations();
}

}  // namespace svc
