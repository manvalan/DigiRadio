// uses-cert: stamp-file GOLD 9ECE-9882-9530-59CB
/// @file
/// The order of the migration: saved list first, legacy list only without.

#include "svc/station_migration.hpp"

#include <expected>

#include "svc/station_blob_codec.hpp"
#include "svc/station_constants.hpp"

namespace svc {

// uses-cert: stamp GOLD B9B8-0074-DD80-9E40
StationMigration::StationMigration(IKeyValueStore& store,
                                   const ILegacyStations& legacy,
                                   IStationLoad& target) noexcept
    : store_(store), legacy_(legacy), target_(target)
{
}

// uses-cert: stamp GOLD 8BAE-3A00-2148-34E0
std::expected<void, StationLoadError> StationMigration::load()
{
    const auto saved = store_.read(StoreKey::Stations);
    if (saved) {
        return saved->has_value() ? keepSaved() : importLegacy();
    }
    // A value too long to read still exists: the list reports it.
    return saved.error() == StoreError::TooLarge ? keepSaved() : retryLater();
}

// uses-cert: stamp GOLD 901D-26C4-9B17-64C1
StationListCondition StationMigration::condition() const
{
    return target_.condition();
}

// uses-cert: stamp GOLD D855-6F29-0C5A-76F1
LegacyImportReport StationMigration::report() const
{
    return {outcome_.load(), skipped_.load()};
}

// uses-cert: stamp GOLD 8440-031B-A9FA-E1E5
std::expected<void, StationLoadError> StationMigration::keepSaved()
{
    if (outcome_ == LegacyMigration::Imported) {
        return target_.load();
    }
    return finish(LegacyMigration::NotNeeded);
}

// uses-cert: stamp GOLD 3B45-BAFC-14E9-F878
std::expected<void, StationLoadError> StationMigration::importLegacy()
{
    const auto text = legacy_.read();
    if (!text) {
        return text.error() == LegacyReadError::TooLarge
                   ? finish(LegacyMigration::Broken)
                   : retryLater();
    }
    if (!text->has_value()) {
        return finish(LegacyMigration::NothingToImport);
    }
    const auto import = LegacyStationsCodec::decode(**text);
    return import ? save(*import) : finish(LegacyMigration::Broken);
}

// uses-cert: stamp GOLD 5AAF-DA84-C631-E3AB
std::expected<void, StationLoadError> StationMigration::save(
    const LegacyImport& import)
{
    if (!store_.write(StoreKey::Stations,
                      StationBlobCodec::encode(import.list))) {
        return retryLater();
    }
    skipped_ = import.skipped;
    return finish(LegacyMigration::Imported);
}

// uses-cert: stamp GOLD AD63-1BFD-7B9D-8DEE
std::expected<void, StationLoadError> StationMigration::finish(
    LegacyMigration outcome)
{
    outcome_ = outcome;
    return target_.load();
}

// uses-cert: stamp GOLD 509F-0A2C-5DB1-27B4
std::expected<void, StationLoadError> StationMigration::retryLater()
{
    outcome_ = LegacyMigration::Retry;
    return std::unexpected(StationLoadError::ReadFailed);
}

}  // namespace svc
