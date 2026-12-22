// uses-cert: stamp-file GOLD 2AA2-017A-F38C-69B1
/// @file
/// Loading and saving of the station list.

#include "svc/station_store.hpp"

#include <expected>
#include <string_view>
#include <utility>
#include <vector>

#include "svc/station_blob_codec.hpp"
#include "svc/station_constants.hpp"

namespace svc {

// uses-cert: stamp GOLD 5B13-85D3-66DE-9EFC
std::expected<ResetConfirmation, StationListError> ResetConfirmation::make(
    std::string_view text)
{
    if (text != kStationsResetConfirmation) {
        return std::unexpected(StationListError::NotConfirmed);
    }
    return ResetConfirmation{};
}

// uses-cert: stamp GOLD 9CB0-4583-EC27-58EF
StationStore::StationStore(IKeyValueStore& store) : store_(store) {}

// uses-cert: stamp GOLD C42A-5F81-D989-48F2
std::expected<void, StationLoadError> StationStore::failedRead(
    StoreError error)
{
    // A value too long for the store never becomes readable by retrying.
    if (error == StoreError::TooLarge) {
        condition_ = StationListCondition::Unreadable;
        return std::unexpected(StationLoadError::Corrupt);
    }
    return std::unexpected(StationLoadError::ReadFailed);
}

// uses-cert: stamp GOLD 5DDA-3E35-2E59-9328
std::expected<void, StationLoadError> StationStore::load()
{
    list_ = StationList{};
    condition_ = StationListCondition::NotLoaded;
    const auto stored = store_.read(StoreKey::Stations);
    if (!stored) {
        return failedRead(stored.error());
    }
    if (!stored->has_value()) {
        condition_ = StationListCondition::Loaded;
        return {};
    }
    auto decoded = StationBlobCodec::decode(**stored);
    if (!decoded) {
        condition_ = StationListCondition::Unreadable;
        return std::unexpected(StationLoadError::Corrupt);
    }
    list_ = std::move(*decoded);
    condition_ = StationListCondition::Loaded;
    return {};
}

// uses-cert: stamp GOLD 59AD-EE3D-690B-2396
StationListCondition StationStore::condition() const { return condition_; }

// uses-cert: stamp GOLD EFF7-F264-9963-8323
std::vector<Station> StationStore::list() const
{
    return list_.stations();
}

// uses-cert: stamp GOLD 349E-18CF-BB49-9FAC
std::expected<void, StationListError> StationStore::add(Station station)
{
    StationList next = list_;
    if (const auto added = next.add(std::move(station)); !added) {
        return added;
    }
    return commit(std::move(next));
}

// uses-cert: stamp GOLD C20B-3CE4-81BF-A21F
std::expected<void, StationListError> StationStore::removeAt(PresetIndex index)
{
    StationList next = list_;
    if (const auto removed = next.removeAt(index); !removed) {
        return removed;
    }
    return commit(std::move(next));
}

// uses-cert: stamp GOLD 3582-3C5D-9B20-227E
std::expected<void, StationListError> StationStore::reorder(PresetIndex from,
                                                            PresetIndex to)
{
    StationList next = list_;
    if (const auto moved = next.reorder(from, to); !moved) {
        return moved;
    }
    return commit(std::move(next));
}

// uses-cert: stamp GOLD 6303-F75D-FB15-2BBC
std::expected<void, StationListError> StationStore::resetUnreadable(
    ResetConfirmation /*confirmation*/)
{
    if (condition_ != StationListCondition::Unreadable) {
        return std::unexpected(StationListError::NotUnreadable);
    }
    if (!store_.write(StoreKey::Stations,
                      StationBlobCodec::encode(StationList{}))) {
        return std::unexpected(StationListError::PersistFailed);
    }
    condition_ = StationListCondition::Loaded;
    return {};
}

// uses-cert: stamp GOLD B88B-24C9-5B9D-2B12
std::expected<void, StationListError> StationStore::commit(StationList next)
{
    if (condition_ != StationListCondition::Loaded ||
        !store_.write(StoreKey::Stations, StationBlobCodec::encode(next))) {
        return std::unexpected(StationListError::PersistFailed);
    }
    list_ = std::move(next);
    return {};
}

}  // namespace svc
