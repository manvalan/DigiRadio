// uses-cert: stamp-file GOLD 6654-1A30-3A1F-144F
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

// uses-cert: stamp GOLD A5CD-0589-9AAC-D16B
StationStore::StationStore(IKeyValueStore& store) : store_(store) {}

// uses-cert: stamp GOLD 75B5-E964-8CA9-B5B7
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

// uses-cert: stamp GOLD F2E4-B7FC-50C5-0E5C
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

// uses-cert: stamp GOLD 2E08-6A48-E4F4-8AEF
StationListCondition StationStore::condition() const { return condition_; }

// uses-cert: stamp GOLD 36ED-D6A1-B669-9619
const std::vector<Station>& StationStore::list() const
{
    return list_.stations();
}

// uses-cert: stamp GOLD 95B5-B863-4B2C-F577
std::expected<void, StationListError> StationStore::add(Station station)
{
    StationList next = list_;
    if (const auto added = next.add(std::move(station)); !added) {
        return added;
    }
    return commit(std::move(next));
}

// uses-cert: stamp GOLD 864F-4C59-5B75-CCA2
std::expected<void, StationListError> StationStore::removeAt(PresetIndex index)
{
    StationList next = list_;
    if (const auto removed = next.removeAt(index); !removed) {
        return removed;
    }
    return commit(std::move(next));
}

// uses-cert: stamp GOLD C3CB-1A4D-7F61-4858
std::expected<void, StationListError> StationStore::reorder(PresetIndex from,
                                                            PresetIndex to)
{
    StationList next = list_;
    if (const auto moved = next.reorder(from, to); !moved) {
        return moved;
    }
    return commit(std::move(next));
}

// uses-cert: stamp GOLD 50BC-8DCA-1317-CB1C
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

// uses-cert: stamp GOLD EBDD-0735-D8FA-7FF4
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
