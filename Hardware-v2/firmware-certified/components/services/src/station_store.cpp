// uses-cert: stamp-file GOLD 9776-E5E0-D64E-3258
/// @file
/// Loading and saving of the station list.

#include "svc/station_store.hpp"

#include <expected>
#include <utility>
#include <vector>

#include "svc/station_blob_codec.hpp"
#include "svc/station_constants.hpp"

namespace svc {

// uses-cert: stamp GOLD CACD-47B1-EB32-A170
StationStore::StationStore(IKeyValueStore& store) : store_(store) {}

// uses-cert: stamp GOLD 4D21-4FFC-3A8E-F6B7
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

// uses-cert: stamp GOLD 3D1F-0FFB-A85F-5992
const std::vector<Station>& StationStore::list() const
{
    return list_.stations();
}

// uses-cert: stamp GOLD A474-EA08-1EA6-2A07
std::expected<void, StationListError> StationStore::add(Station station)
{
    StationList next = list_;
    if (const auto added = next.add(std::move(station)); !added) {
        return added;
    }
    return commit(std::move(next));
}

// uses-cert: stamp GOLD C5C6-3A98-0842-349B
std::expected<void, StationListError> StationStore::removeAt(std::size_t index)
{
    StationList next = list_;
    if (const auto removed = next.removeAt(index); !removed) {
        return removed;
    }
    return commit(std::move(next));
}

// uses-cert: stamp GOLD C628-D580-004B-1596
std::expected<void, StationListError> StationStore::reorder(std::size_t from,
                                                            std::size_t to)
{
    StationList next = list_;
    if (const auto moved = next.reorder(from, to); !moved) {
        return moved;
    }
    return commit(std::move(next));
}

// uses-cert: stamp GOLD 76A0-EC5F-DE82-1078
std::expected<void, StationListError> StationStore::commit(StationList next)
{
    if (!store_.write(kStationsKey, StationBlobCodec::encode(next))) {
        return std::unexpected(StationListError::PersistFailed);
    }
    list_ = std::move(next);
    return {};
}

}  // namespace svc
