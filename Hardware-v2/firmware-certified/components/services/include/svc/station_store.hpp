// uses-cert: stamp-file GOLD 6F1E-BE20-059D-63FE
/// @file
/// The station list, kept in the key-value store.
#pragma once

#include <cstdint>
#include <expected>
#include <vector>

#include "svc/key_value_store.hpp"
#include "svc/station_list.hpp"

namespace svc {

/// Why the saved list could not be loaded.
enum class StationLoadError : std::uint8_t { ReadFailed, Corrupt };

/// Station list in RAM, backed by the stored blob.
// uses-cert: stamp GOLD F71D-C1DD-4513-C880
class StationStore {
public:
    /// Starts empty; load() brings in the saved list.
    explicit StationStore(IKeyValueStore& store);

    /// Takes the saved list. On error the list is empty and the stored
    /// bytes are left as they are.
    [[nodiscard]] std::expected<void, StationLoadError> load();

    /// The stations, first to last.
    [[nodiscard]] const std::vector<Station>& list() const;

    /// Appends a station and saves the list.
    [[nodiscard]] std::expected<void, StationListError> add(Station station);


    /// Deletes the station at this position and saves the list.
    [[nodiscard]] std::expected<void, StationListError> removeAt(
        std::size_t index);


    /// Moves a station to another position and saves the list.
    [[nodiscard]] std::expected<void, StationListError> reorder(
        std::size_t from, std::size_t to);

private:
    /// Writes the changed list and only then makes it the current one.
    [[nodiscard]] std::expected<void, StationListError> commit(
        StationList next);

    IKeyValueStore& store_;
    StationList list_;
};

}  // namespace svc
