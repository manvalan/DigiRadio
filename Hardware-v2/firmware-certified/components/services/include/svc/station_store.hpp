// uses-cert: stamp-file GOLD CA52-41D7-EEDF-2220
/// @file
/// The station list, kept in the key-value store.
#pragma once

#include <cstdint>
#include <expected>
#include <vector>

#include "svc/key_value_store.hpp"
#include "svc/station_list.hpp"
#include "svc/station_store_port.hpp"

namespace svc {

/// Why the saved list could not be loaded.
enum class StationLoadError : std::uint8_t { ReadFailed, Corrupt };

/// Station list in RAM, backed by the stored blob. Until a load succeeds the
/// saved bytes are unknown, so no change may write over them.
// uses-cert: stamp GOLD 3BB7-4ADE-B957-4CE3
class StationStore final : public IStationStore {
public:
    /// Starts empty and refuses changes until load() succeeds, so a list it
    /// could not read is never written over.
    explicit StationStore(IKeyValueStore& store);

    /// Takes the saved list. On error the list is empty and the stored
    /// bytes are left as they are.
    [[nodiscard]] std::expected<void, StationLoadError> load();

    /// What the last load() found.
    [[nodiscard]] StationListCondition condition() const override;

    /// The stations, first to last.
    [[nodiscard]] const std::vector<Station>& list() const override;

    /// Appends a station and saves the list.
    [[nodiscard]] std::expected<void, StationListError> add(
        Station station) override;

    /// Deletes the station at this position and saves the list.
    [[nodiscard]] std::expected<void, StationListError> removeAt(
        std::size_t index) override;

    /// Moves a station to another position and saves the list.
    [[nodiscard]] std::expected<void, StationListError> reorder(
        std::size_t from, std::size_t to) override;

private:
    /// Writes the changed list and only then makes it the current one.
    [[nodiscard]] std::expected<void, StationListError> commit(
        StationList next);

    IKeyValueStore& store_;
    StationList list_;
    StationListCondition condition_{StationListCondition::NotLoaded};
};

}  // namespace svc
