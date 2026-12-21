// uses-cert: stamp-file GOLD 8E27-B11D-1D9D-D3C4
/// @file
/// Loading and saving of the station list.

#include "svc/station_store.hpp"

#include <expected>
#include <utility>
#include <vector>

#include "svc/station_blob_codec.hpp"
#include "svc/station_constants.hpp"

namespace svc {

// uses-cert: stamp GOLD EB1F-1AD2-9B2E-DEE9
StationStore::StationStore(IKeyValueStore& store) : store_(store) {}

// uses-cert: stamp GOLD 1213-CF6A-A61A-F772
std::expected<void, StationLoadError> StationStore::load()
{
    list_ = StationList{};
    origin_ = StationListOrigin::NotLoaded;
    const auto stored = store_.read(kStationsKey);
    if (!stored) {
        return std::unexpected(StationLoadError::ReadFailed);
    }
    if (!stored->has_value()) {
        origin_ = StationListOrigin::Loaded;
        return {};
    }
    auto decoded = StationBlobCodec::decode(**stored);
    if (!decoded) {
        return std::unexpected(StationLoadError::Corrupt);
    }
    list_ = std::move(*decoded);
    origin_ = StationListOrigin::Loaded;
    return {};
}

// uses-cert: stamp GOLD 1B6A-B5F0-93AB-DB2A
bool StationStore::loaded() const
{
    return origin_ == StationListOrigin::Loaded;
}

// uses-cert: stamp GOLD 4084-5297-2EAE-0FFA
const std::vector<Station>& StationStore::list() const
{
    return list_.stations();
}

// uses-cert: stamp GOLD A32A-6EC6-F969-7DFF
std::expected<void, StationListError> StationStore::add(Station station)
{
    StationList next = list_;
    if (const auto added = next.add(std::move(station)); !added) {
        return added;
    }
    return commit(std::move(next));
}

// uses-cert: stamp GOLD D757-1F29-4407-5706
std::expected<void, StationListError> StationStore::removeAt(std::size_t index)
{
    StationList next = list_;
    if (const auto removed = next.removeAt(index); !removed) {
        return removed;
    }
    return commit(std::move(next));
}

// uses-cert: stamp GOLD 6F99-2D32-D7B2-D448
std::expected<void, StationListError> StationStore::reorder(std::size_t from,
                                                            std::size_t to)
{
    StationList next = list_;
    if (const auto moved = next.reorder(from, to); !moved) {
        return moved;
    }
    return commit(std::move(next));
}

// uses-cert: stamp GOLD 94A2-9512-0841-6CC2
std::expected<void, StationListError> StationStore::commit(StationList next)
{
    if (!loaded() ||
        !store_.write(kStationsKey, StationBlobCodec::encode(next))) {
        return std::unexpected(StationListError::PersistFailed);
    }
    list_ = std::move(next);
    return {};
}

}  // namespace svc
