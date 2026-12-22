// uses-cert: stamp-file GOLD A711-6249-3A85-E05B
/// @file
/// The order of the migration: saved list first, legacy list only without.

#include "svc/station_migration.hpp"

#include <expected>

#include "svc/station_blob_codec.hpp"
#include "svc/station_constants.hpp"

namespace svc {

// uses-cert: stamp GOLD F702-98FB-9B37-1361
StationMigration::StationMigration(IKeyValueStore& store,
                                   const ILegacyStations& legacy,
                                   IStationLoad& target) noexcept
    : store_(store), legacy_(legacy), target_(target)
{
}

// uses-cert: stamp GOLD 61A0-8AB9-E4BE-130A
std::expected<void, StationLoadError> StationMigration::load()
{
    const auto saved = store_.read(kStationsKey);
    if (saved) {
        return saved->has_value() ? keepSaved() : importLegacy();
    }
    // A value too long to read still exists: the list reports it.
    return saved.error() == StoreError::TooLarge ? keepSaved() : retryLater();
}

// uses-cert: stamp GOLD 0D67-C3AA-2FEC-DFA2
StationListCondition StationMigration::condition() const
{
    return target_.condition();
}

// uses-cert: stamp GOLD 2FC8-F7B1-BE31-0457
LegacyImportReport StationMigration::report() const
{
    return {outcome_.load(), skipped_.load()};
}

// uses-cert: stamp GOLD 454C-4749-50A8-B6B8
std::expected<void, StationLoadError> StationMigration::keepSaved()
{
    if (outcome_ == LegacyMigration::Imported) {
        return target_.load();
    }
    return finish(LegacyMigration::NotNeeded);
}

// uses-cert: stamp GOLD 3149-107A-D1E0-B781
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

// uses-cert: stamp GOLD 3D4F-4231-AA86-0670
std::expected<void, StationLoadError> StationMigration::save(
    const LegacyImport& import)
{
    if (!store_.write(kStationsKey, StationBlobCodec::encode(import.list))) {
        return retryLater();
    }
    skipped_ = import.skipped;
    return finish(LegacyMigration::Imported);
}

// uses-cert: stamp GOLD 09BA-FDDA-3980-499B
std::expected<void, StationLoadError> StationMigration::finish(
    LegacyMigration outcome)
{
    outcome_ = outcome;
    return target_.load();
}

// uses-cert: stamp GOLD 76E0-CD35-858E-2589
std::expected<void, StationLoadError> StationMigration::retryLater()
{
    outcome_ = LegacyMigration::Retry;
    return std::unexpected(StationLoadError::ReadFailed);
}

}  // namespace svc
