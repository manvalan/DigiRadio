// uses-cert: stamp-file GOLD B382-479F-F7CE-A72A
/// @file
/// Imports the legacy station list once, then loads the list.
#pragma once

#include <atomic>
#include <cstdint>
#include <expected>

#include "svc/key_value_store.hpp"
#include "svc/legacy_stations_codec.hpp"
#include "svc/legacy_stations_port.hpp"
#include "svc/migration_status_port.hpp"
#include "svc/station_store_port.hpp"

namespace svc {

/// Stands in front of the station list: while this firmware has no saved
/// list it imports the legacy one. "Already migrated" is the presence of the
/// saved list, so an emptied or reset list is never imported again. While a
/// read or a write fails the list is not loaded, so no change can be saved
/// and hide the legacy stations.
// uses-cert: stamp GOLD D6ED-D9E4-E22C-F206
class StationMigration final : public IStationLoad, public IMigrationStatus {
public:
    /// The store of this firmware, the legacy reader and the list to load,
    /// which must all outlive the migration.
    StationMigration(IKeyValueStore& store, const ILegacyStations& legacy,
                     IStationLoad& target) noexcept;

    /// Imports when due and loads the list. ReadFailed asks for a later
    /// call.
    [[nodiscard]] std::expected<void, StationLoadError> load() override;

    /// The condition of the loaded list.
    [[nodiscard]] StationListCondition condition() const override;

    /// What the migration did.
    [[nodiscard]] LegacyImportReport report() const override;

private:
    /// Loads the list that is already there.
    [[nodiscard]] std::expected<void, StationLoadError> keepSaved();

    /// Reads the legacy list and deals with what it finds.
    [[nodiscard]] std::expected<void, StationLoadError> importLegacy();

    /// Saves the imported list and loads it.
    [[nodiscard]] std::expected<void, StationLoadError> save(
        const LegacyImport& import);

    /// Records the outcome and loads the list.
    [[nodiscard]] std::expected<void, StationLoadError> finish(
        LegacyMigration outcome);

    /// Records that the next load must try again.
    [[nodiscard]] std::expected<void, StationLoadError> retryLater();

    IKeyValueStore& store_;
    const ILegacyStations& legacy_;
    IStationLoad& target_;
    std::atomic<LegacyMigration> outcome_{LegacyMigration::NotRun};
    std::atomic<std::uint8_t> skipped_{0};
};

}  // namespace svc
