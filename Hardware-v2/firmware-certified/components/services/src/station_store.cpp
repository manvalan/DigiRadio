// uses-cert: stamp-file GOLD 7AE2-8797-BB78-9F63
/// @file
/// Loading and saving of the station list.

#include "svc/station_store.hpp"

#include <expected>
#include <utility>
#include <vector>

#include "svc/station_blob_codec.hpp"
#include "svc/station_constants.hpp"

namespace svc {

// uses-cert: stamp GOLD BCA2-92ED-583F-59AB
StationStore::StationStore(IKeyValueStore& store) : store_(store) {}

// uses-cert: stamp GOLD 02A5-30A9-11FE-FCD1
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

// uses-cert: stamp GOLD 3B52-0AFF-01C1-553A
const std::vector<Station>& StationStore::list() const
{
    return list_.stations();
}

// uses-cert: stamp GOLD 2E16-234A-6707-39B0
std::expected<void, StationListError> StationStore::add(Station station)
{
    StationList next = list_;
    if (const auto added = next.add(std::move(station)); !added) {
        return added;
    }
    return commit(std::move(next));
}

// uses-cert: stamp GOLD B010-C588-9946-184E
std::expected<void, StationListError> StationStore::removeAt(std::size_t index)
{
    StationList next = list_;
    if (const auto removed = next.removeAt(index); !removed) {
        return removed;
    }
    return commit(std::move(next));
}

// uses-cert: stamp GOLD 1739-DC2F-B387-733D
std::expected<void, StationListError> StationStore::commit(StationList next)
{
    if (!store_.write(kStationsKey, StationBlobCodec::encode(next))) {
        return std::unexpected(StationListError::PersistFailed);
    }
    list_ = std::move(next);
    return {};
}

}  // namespace svc
