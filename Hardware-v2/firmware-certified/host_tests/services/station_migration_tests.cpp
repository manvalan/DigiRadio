// uses-cert: stamp-file GOLD C1F9-5544-6516-652C
/// @file
/// Tests of the one-time import of the legacy station list.
#include <gtest/gtest.h>

#include "typed_values.hpp"
#include "fake_key_value_store.hpp"
#include "fake_legacy_stations.hpp"
#include "legacy_test_constants.hpp"
#include "svc/station_blob_codec.hpp"
#include "svc/station_constants.hpp"
#include "svc/station_migration.hpp"
#include "svc/station_store.hpp"

namespace {

using svc_test::at;

using namespace legacy_test;
using station_test::FakeKeyValueStore;
using svc::LegacyMigration;
using svc::StationListCondition;

/// A station store and its migration over the two fakes.
// uses-cert: stamp GOLD D948-A462-95FC-B6C2
class MigrationFixture : public ::testing::Test {
protected:
    /// The outcome after a load that must succeed.
    // uses-cert: stamp GOLD D900-042B-0A47-F5E5
    LegacyMigration loaded()
    {
        EXPECT_TRUE(migration_.load().has_value());
        return migration_.report().outcome;
    }

    /// The same flash after a restart.
    // uses-cert: stamp GOLD 5BC4-A677-F366-B61B
    LegacyMigration loadedAfterRestart()
    {
        svc::StationStore store{flash_};
        svc::StationMigration migration{flash_, legacy_, store};
        EXPECT_TRUE(migration.load().has_value());
        EXPECT_EQ(store.list().size(), store_.list().size());
        return migration.report().outcome;
    }

    FakeKeyValueStore flash_;
    FakeLegacyStations legacy_;
    svc::StationStore store_{flash_};
    svc::StationMigration migration_{flash_, legacy_, store_};
};

}  // namespace

/// Before the first load nothing has happened.
// uses-cert: stamp GOLD B9A6-D6CB-4FCA-4D2C
TEST_F(MigrationFixture, StartsNotRun)
{
    EXPECT_EQ(migration_.report().outcome, LegacyMigration::NotRun);
    EXPECT_EQ(migration_.condition(), StationListCondition::NotLoaded);
}

/// A valid legacy list is saved once and becomes the list.
// uses-cert: stamp GOLD 8B20-8998-DA44-0FBF
TEST_F(MigrationFixture, ImportsAValidList)
{
    legacy_.state().text = kValidList;

    EXPECT_EQ(loaded(), LegacyMigration::Imported);
    EXPECT_EQ(flash_.state().writes, 1);
    ASSERT_EQ(store_.list().size(), 2);
    EXPECT_EQ(store_.list().front().name(), kFirstName);
    EXPECT_EQ(store_.list().back().name(), kSecondName);
}

/// An empty legacy list is imported as an empty list.
// uses-cert: stamp GOLD 1B3B-20D7-74F4-0DC8
TEST_F(MigrationFixture, ImportsAnEmptyList)
{
    legacy_.state().text = std::string(kEmptyLists.front());

    EXPECT_EQ(loaded(), LegacyMigration::Imported);
    EXPECT_EQ(flash_.state().writes, 1);
    EXPECT_TRUE(store_.list().empty());
}

/// Refused stations are counted in the report.
// uses-cert: stamp GOLD C82C-9416-E7D3-CADD
TEST_F(MigrationFixture, ReportsTheSkippedStations)
{
    legacy_.state().text = kPartlyRefused;

    EXPECT_EQ(loaded(), LegacyMigration::Imported);
    EXPECT_EQ(migration_.report().skipped, kPartlyRefusedSkipped);
}

/// Broken text imports nothing and writes nothing.
// uses-cert: stamp GOLD 0A07-1231-9889-DE44
TEST_F(MigrationFixture, ImportsNothingFromBrokenText)
{
    for (const auto text : kBrokenLists) {
        legacy_.state().text = std::string(text);

        EXPECT_EQ(loaded(), LegacyMigration::Broken) << text;
        EXPECT_EQ(migration_.condition(), StationListCondition::Loaded);
    }
    EXPECT_EQ(flash_.state().writes, 0);
    EXPECT_TRUE(store_.list().empty());
}

/// A text too long to be a list is broken too.
// uses-cert: stamp GOLD BCA0-A971-B1C1-8E07
TEST_F(MigrationFixture, ATooLongTextIsBroken)
{
    legacy_.state().failure = svc::LegacyReadError::TooLarge;

    EXPECT_EQ(loaded(), LegacyMigration::Broken);
    EXPECT_EQ(flash_.state().writes, 0);
    EXPECT_EQ(migration_.condition(), StationListCondition::Loaded);
}

/// Without a legacy list there is nothing to do.
// uses-cert: stamp GOLD AF5D-72F1-418B-5FE8
TEST_F(MigrationFixture, FindsNothingToImport)
{
    EXPECT_EQ(loaded(), LegacyMigration::NothingToImport);
    EXPECT_EQ(flash_.state().writes, 0);
    EXPECT_EQ(migration_.condition(), StationListCondition::Loaded);
}

/// With a saved list, even an empty one, the legacy is not read.
// uses-cert: stamp GOLD E924-4256-011B-34BF
TEST_F(MigrationFixture, DoesNotReadTheLegacyWhenAListIsSaved)
{
    legacy_.state().text = kValidList;
    flash_.state().values[svc::StoreKey::Stations] =
        svc::StationBlobCodec::encode(svc::StationList{});

    EXPECT_EQ(loaded(), LegacyMigration::NotNeeded);
    EXPECT_EQ(legacy_.state().reads, 0);
    EXPECT_TRUE(store_.list().empty());
}

/// A damaged saved list is reported, never replaced by the legacy one.
// uses-cert: stamp GOLD 58B0-46CA-2160-DDF9
TEST_F(MigrationFixture, KeepsADamagedSavedList)
{
    legacy_.state().text = kValidList;
    flash_.state().values[svc::StoreKey::Stations] = {0};

    const auto result = migration_.load();

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), svc::StationLoadError::Corrupt);
    EXPECT_EQ(migration_.report().outcome, LegacyMigration::NotNeeded);
    EXPECT_EQ(legacy_.state().reads, 0);
    EXPECT_EQ(flash_.state().writes, 0);
}

/// A saved value too long to read is a saved list as well.
// uses-cert: stamp GOLD 1CAF-C879-D2FF-1F72
TEST_F(MigrationFixture, TreatsATooLongSavedValueAsSaved)
{
    flash_.state().readFailure = svc::StoreError::TooLarge;

    EXPECT_FALSE(migration_.load().has_value());
    EXPECT_EQ(migration_.condition(), StationListCondition::Unreadable);
    EXPECT_EQ(legacy_.state().reads, 0);
}

/// The second start finds the saved list and leaves the legacy alone.
// uses-cert: stamp GOLD A283-9AF4-749D-CE29
TEST_F(MigrationFixture, DoesNotImportTwice)
{
    legacy_.state().text = kValidList;
    EXPECT_EQ(loaded(), LegacyMigration::Imported);
    legacy_.state().text = std::string(kEmptyLists.front());

    EXPECT_EQ(loadedAfterRestart(), LegacyMigration::NotNeeded);
    EXPECT_EQ(legacy_.state().reads, 1);
    EXPECT_EQ(flash_.state().writes, 1);
}

/// Loading again keeps the report of the import.
// uses-cert: stamp GOLD E410-A132-6CF7-3A47
TEST_F(MigrationFixture, KeepsTheImportedOutcome)
{
    legacy_.state().text = kValidList;
    EXPECT_EQ(loaded(), LegacyMigration::Imported);

    EXPECT_EQ(loaded(), LegacyMigration::Imported);
}

/// While the legacy cannot be read, nothing can be changed.
// uses-cert: stamp GOLD 4B8B-8282-1B9C-1E4E
TEST_F(MigrationFixture, AFailedLegacyReadIsTriedAgain)
{
    legacy_.state().text = kValidList;
    legacy_.state().failure = svc::LegacyReadError::ReadFailed;
    EXPECT_FALSE(migration_.load().has_value());
    EXPECT_EQ(migration_.report().outcome, LegacyMigration::Retry);
    EXPECT_EQ(migration_.condition(), StationListCondition::NotLoaded);
    EXPECT_FALSE(store_.removeAt(at(0)).has_value());

    legacy_.state().failure.reset();

    EXPECT_EQ(loaded(), LegacyMigration::Imported);
}

/// A failed read of the saved list leaves the legacy untouched.
// uses-cert: stamp GOLD 21CA-12B3-4094-2C6C
TEST_F(MigrationFixture, AFailedSavedReadIsTriedAgain)
{
    flash_.state().readFailure = svc::StoreError::ReadFailed;

    EXPECT_FALSE(migration_.load().has_value());
    EXPECT_EQ(migration_.report().outcome, LegacyMigration::Retry);
    EXPECT_EQ(legacy_.state().reads, 0);
}

/// A failed save is tried again.
// uses-cert: stamp GOLD 3B09-4CE6-8AC7-B8E8
TEST_F(MigrationFixture, AFailedWriteIsTriedAgain)
{
    legacy_.state().text = kValidList;
    flash_.state().writeFailure = svc::StoreError::WriteFailed;
    const auto result = migration_.load();
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), svc::StationLoadError::ReadFailed);
    EXPECT_EQ(migration_.condition(), StationListCondition::NotLoaded);

    flash_.state().writeFailure.reset();

    EXPECT_EQ(loaded(), LegacyMigration::Imported);
    EXPECT_EQ(store_.list().size(), 2);
}
