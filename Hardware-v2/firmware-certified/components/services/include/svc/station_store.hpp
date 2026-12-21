// uses-cert: stamp-file GOLD 4AE3-6C29-9A1A-EE7B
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
// uses-cert: stamp GOLD 105F-747E-0B2D-3DA8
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

private:
    /// Writes the changed list and only then makes it the current one.
    [[nodiscard]] std::expected<void, StationListError> commit(
        StationList next);

    IKeyValueStore& store_;
    StationList list_;
};

}  // namespace svc
