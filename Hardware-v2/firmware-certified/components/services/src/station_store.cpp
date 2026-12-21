// uses-cert: stamp-file GOLD 5030-1BFC-C4CE-7C77
/// @file
/// Loading and saving of the station list.

#include "svc/station_store.hpp"

#include <expected>
#include <utility>
#include <vector>

#include "svc/station_blob_codec.hpp"
#include "svc/station_constants.hpp"

namespace svc {

// uses-cert: stamp GOLD 80CD-0E4B-25AC-3917
StationStore::StationStore(IKeyValueStore& store) : store_(store) {}

// uses-cert: stamp GOLD A938-0D9E-C9A5-EB26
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

// uses-cert: stamp GOLD 5034-7EEE-36B0-79CC
const std::vector<Station>& StationStore::list() const
{
    return list_.stations();
}

// uses-cert: stamp GOLD 9F44-6193-58B6-CC99
std::expected<void, StationListError> StationStore::add(Station station)
{
    StationList next = list_;
    if (const auto added = next.add(std::move(station)); !added) {
        return added;
    }
    return commit(std::move(next));
}

// uses-cert: stamp GOLD 0E89-584A-6860-014C
std::expected<void, StationListError> StationStore::commit(StationList next)
{
    if (!store_.write(kStationsKey, StationBlobCodec::encode(next))) {
        return std::unexpected(StationListError::PersistFailed);
    }
    list_ = std::move(next);
    return {};
}

}  // namespace svc
