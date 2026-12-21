// uses-cert: stamp-file GOLD 1815-2D07-EA4A-EC2C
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

// uses-cert: stamp GOLD 60FF-5C64-C39E-8E33
std::expected<ResetConfirmation, StationListError> ResetConfirmation::create(
    std::string_view text)
{
    if (text != kStationsResetConfirmation) {
        return std::unexpected(StationListError::NotConfirmed);
    }
    return ResetConfirmation{};
}

// uses-cert: stamp GOLD 0033-6987-AC79-EB3B
StationStore::StationStore(IKeyValueStore& store) : store_(store) {}

// uses-cert: stamp GOLD 8F76-BB73-513F-1A5A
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

// uses-cert: stamp GOLD 6B04-B0A7-1211-ABBF
std::expected<void, StationLoadError> StationStore::load()
{
    list_ = StationList{};
    condition_ = StationListCondition::NotLoaded;
    const auto stored = store_.read(kStationsKey);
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

// uses-cert: stamp GOLD 6E07-75CC-C4CB-5950
StationListCondition StationStore::condition() const { return condition_; }

// uses-cert: stamp GOLD 51B1-C464-9C1E-6720
const std::vector<Station>& StationStore::list() const
{
    return list_.stations();
}

// uses-cert: stamp GOLD 76D7-3E36-DE26-227B
std::expected<void, StationListError> StationStore::add(Station station)
{
    StationList next = list_;
    if (const auto added = next.add(std::move(station)); !added) {
        return added;
    }
    return commit(std::move(next));
}

// uses-cert: stamp GOLD 6F26-C1DA-1A22-EDAD
std::expected<void, StationListError> StationStore::removeAt(std::size_t index)
{
    StationList next = list_;
    if (const auto removed = next.removeAt(index); !removed) {
        return removed;
    }
    return commit(std::move(next));
}

// uses-cert: stamp GOLD CDE5-D743-AD00-ADEE
std::expected<void, StationListError> StationStore::reorder(std::size_t from,
                                                            std::size_t to)
{
    StationList next = list_;
    if (const auto moved = next.reorder(from, to); !moved) {
        return moved;
    }
    return commit(std::move(next));
}

// uses-cert: stamp GOLD 07A5-0F6D-3C90-F526
std::expected<void, StationListError> StationStore::resetUnreadable(
    ResetConfirmation /*confirmation*/)
{
    if (condition_ != StationListCondition::Unreadable) {
        return std::unexpected(StationListError::NotUnreadable);
    }
    if (!store_.write(kStationsKey,
                      StationBlobCodec::encode(StationList{}))) {
        return std::unexpected(StationListError::PersistFailed);
    }
    condition_ = StationListCondition::Loaded;
    return {};
}

// uses-cert: stamp GOLD F681-716A-BC49-EBBB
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
