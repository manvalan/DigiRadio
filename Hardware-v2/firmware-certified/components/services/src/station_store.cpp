// uses-cert: stamp-file GOLD 14FB-15A0-D10E-61D9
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

// uses-cert: stamp GOLD 9350-5D01-0978-33FB
std::expected<ResetConfirmation, StationListError> ResetConfirmation::create(
    std::string_view text)
{
    if (text != kStationsResetConfirmation) {
        return std::unexpected(StationListError::NotConfirmed);
    }
    return ResetConfirmation{};
}

// uses-cert: stamp GOLD 2683-1077-95C7-934C
StationStore::StationStore(IKeyValueStore& store) : store_(store) {}

// uses-cert: stamp GOLD 801D-2B86-ED84-7CD5
std::expected<void, StationLoadError> StationStore::load()
{
    list_ = StationList{};
    condition_ = StationListCondition::NotLoaded;
    const auto stored = store_.read(kStationsKey);
    if (!stored) {
        return std::unexpected(StationLoadError::ReadFailed);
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

// uses-cert: stamp GOLD A191-25F7-0509-B27A
StationListCondition StationStore::condition() const { return condition_; }

// uses-cert: stamp GOLD 78F9-A05A-20F0-CF8F
const std::vector<Station>& StationStore::list() const
{
    return list_.stations();
}

// uses-cert: stamp GOLD 13EB-9E5F-3D0D-019E
std::expected<void, StationListError> StationStore::add(Station station)
{
    StationList next = list_;
    if (const auto added = next.add(std::move(station)); !added) {
        return added;
    }
    return commit(std::move(next));
}

// uses-cert: stamp GOLD 8DAE-36DD-52C2-75BF
std::expected<void, StationListError> StationStore::removeAt(std::size_t index)
{
    StationList next = list_;
    if (const auto removed = next.removeAt(index); !removed) {
        return removed;
    }
    return commit(std::move(next));
}

// uses-cert: stamp GOLD 3682-D983-73BC-8FC6
std::expected<void, StationListError> StationStore::reorder(std::size_t from,
                                                            std::size_t to)
{
    StationList next = list_;
    if (const auto moved = next.reorder(from, to); !moved) {
        return moved;
    }
    return commit(std::move(next));
}

// uses-cert: stamp GOLD 4B7F-8942-196F-F7D8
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

// uses-cert: stamp GOLD 7564-5626-7D1B-9BAA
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
