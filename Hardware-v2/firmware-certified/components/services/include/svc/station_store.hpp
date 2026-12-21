// uses-cert: stamp-file GOLD 72A5-4CA0-215F-8E34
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
// uses-cert: stamp GOLD 8D33-AC31-DB4E-FBEE
class StationStore {
public:
    /// Starts empty; load() brings in the saved list.
    explicit StationStore(IKeyValueStore& store);

    /// Takes the saved list. On error the list is empty and the stored
    /// bytes are left as they are.
    [[nodiscard]] std::expected<void, StationLoadError> load();

    /// The stations, first to last.
    [[nodiscard]] const std::vector<Station>& list() const;

private:
    IKeyValueStore& store_;
    StationList list_;
};

}  // namespace svc
