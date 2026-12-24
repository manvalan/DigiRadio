// uses-cert: stamp-file GOLD B0FD-0C3F-74C1-768C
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

// uses-cert: stamp GOLD BB8F-7E89-C63B-5937
std::expected<ResetConfirmation, StationListError> ResetConfirmation::make(
    std::string_view text)
{
    if (text != kStationsResetConfirmation) {
        return std::unexpected(StationListError::NotConfirmed);
    }
    return ResetConfirmation{};
}

// uses-cert: stamp GOLD EDB7-100F-DC24-D026
StationStore::StationStore(IKeyValueStore& store) : store_(store) {}

// uses-cert: stamp GOLD 708B-3DC4-4717-4606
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

// uses-cert: stamp GOLD 8224-B7CC-BFE1-BD59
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

// uses-cert: stamp GOLD 277B-29A6-529F-B6BD
StationListCondition StationStore::condition() const { return condition_; }

// uses-cert: stamp GOLD 958B-7C0C-6AA8-DCC7
std::vector<Station> StationStore::list() const
{
    return list_.stations();
}

// uses-cert: stamp GOLD 383E-FE8E-72DC-0A5A
std::expected<void, StationListError> StationStore::add(Station station)
{
    StationList next = list_;
    if (const auto added = next.add(std::move(station)); !added) {
        return added;
    }
    return commit(std::move(next));
}

// uses-cert: stamp GOLD 0573-0A0C-7506-45BF
std::expected<void, StationListError> StationStore::removeAt(PresetIndex index)
{
    StationList next = list_;
    if (const auto removed = next.removeAt(index); !removed) {
        return removed;
    }
    return commit(std::move(next));
}

// uses-cert: stamp GOLD 8339-0D85-956C-FB59
std::expected<void, StationListError> StationStore::reorder(PresetIndex from,
                                                            PresetIndex to)
{
    StationList next = list_;
    if (const auto moved = next.reorder(from, to); !moved) {
        return moved;
    }
    return commit(std::move(next));
}

// uses-cert: stamp GOLD 74F5-BB25-C66F-84CC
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

// uses-cert: stamp GOLD 7EBE-9141-CBF8-6B93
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
