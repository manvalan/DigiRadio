// uses-cert: stamp-file GOLD B8AE-0C10-91AA-A626
/// @file
/// Tests of the read-only NVS reader of the legacy stations, alone and under
/// the migration.
#include <gtest/gtest.h>

#include <optional>
#include <string>
#include <vector>

#include "boot_shell/esp_constants.hpp"
#include "fake_esp_nvs_api.hpp"
#include "fake_key_value_store.hpp"
#include "legacy_test_constants.hpp"
#include "shell_test_constants.hpp"
#include "svc/legacy_station_constants.hpp"
#include "svc/station_migration.hpp"
#include "svc/station_store.hpp"
#include "svc_shell/nvs_legacy_stations.hpp"
#include "reloader_test_constants.hpp"
#include "services_shell_test_constants.hpp"
#include "svc_shell/station_reloader.hpp"

namespace {

using namespace legacy_test;
using svc::LegacyReadError;

/// The reader over an NVS that records every call.
// uses-cert: stamp GOLD 5ADD-D979-953E-095D
class NvsLegacyFixture : public ::testing::Test {
protected:
    // uses-cert: stamp GOLD D421-4794-9810-910C
    void save(const std::string& text) { nvs_.state.texts[kLegacyKey] = text; }

    /// Every session was on the legacy namespace, closed, and nothing that
    /// could change the storage was asked for.
    // uses-cert: stamp GOLD 4E55-6BA0-0D83-9E56
    void expectOnlyReads()
    {
        for (const auto& name : nvs_.state.openedNamespaces) {
            EXPECT_EQ(name, svc::kLegacyNamespace);
        }
        EXPECT_TRUE(nvs_.state.openSessions.empty());
        EXPECT_EQ(nvs_.state.counts.writes, 0);
    }

    boot_shell_test::FakeEspNvsApi nvs_;
    svc_shell::NvsLegacyStations legacy_{nvs_};
};

}  // namespace

/// The stored string is returned as it is.
// uses-cert: stamp GOLD 1F8D-04A4-D397-974D
TEST_F(NvsLegacyFixture, ReadsTheStoredText)
{
    save(kValidList);

    const auto text = legacy_.read();

    ASSERT_TRUE(text.has_value());
    EXPECT_EQ(*text, std::optional<std::string>(kValidList));
    expectOnlyReads();
}

/// A namespace that holds only other keys has no list.
// uses-cert: stamp GOLD 4C0B-0A54-4E39-BA53
TEST_F(NvsLegacyFixture, AMissingKeyIsNothing)
{
    nvs_.state.texts[kOtherLegacyKey] = kOtherValue;

    const auto text = legacy_.read();

    ASSERT_TRUE(text.has_value());
    EXPECT_FALSE(text->has_value());
    expectOnlyReads();
}

/// A radio that never ran the legacy firmware has no namespace at all.
// uses-cert: stamp GOLD 4D72-36A6-DA6F-46E8
TEST_F(NvsLegacyFixture, AMissingNamespaceIsNothing)
{
    nvs_.state.faults.open = boot_shell::kEspErrNvsNotFound;

    const auto text = legacy_.read();

    ASSERT_TRUE(text.has_value());
    EXPECT_FALSE(text->has_value());
    expectOnlyReads();
}

/// The longest text is read; one byte more is too long.
// uses-cert: stamp GOLD BE6C-5804-EDDC-F236
TEST_F(NvsLegacyFixture, BoundsTheLength)
{
    save(std::string(svc::kLegacyStationsMaxBytes, ' '));
    EXPECT_TRUE(legacy_.read().has_value());

    save(std::string(svc::kLegacyStationsMaxBytes + 1, ' '));
    const auto text = legacy_.read();

    ASSERT_FALSE(text.has_value());
    EXPECT_EQ(text.error(), LegacyReadError::TooLarge);
    expectOnlyReads();
}

/// A storage that fails is reported as such, at the open and at the read.
// uses-cert: stamp GOLD B19A-6768-29AF-C5ED
TEST_F(NvsLegacyFixture, ReportsAFailedRead)
{
    save(kValidList);
    nvs_.state.faults.get = boot_shell_test::kEspErrNvsFailed;
    EXPECT_EQ(legacy_.read().error(), LegacyReadError::ReadFailed);

    nvs_.state.faults.open = boot_shell_test::kEspErrNvsFailed;
    EXPECT_EQ(legacy_.read().error(), LegacyReadError::ReadFailed);
    expectOnlyReads();
}

/// The whole migration never changes the legacy namespace.
// uses-cert: stamp GOLD D4A3-D75E-41BE-4472
TEST_F(NvsLegacyFixture, TheMigrationOnlyReadsTheLegacyNamespace)
{
    save(kValidList);
    station_test::FakeKeyValueStore flash;
    svc::StationStore store{flash};
    svc::StationMigration migration{flash, legacy_, store};

    ASSERT_TRUE(migration.load().has_value());

    EXPECT_EQ(store.list().size(), 2);
    EXPECT_EQ(nvs_.state.texts[kLegacyKey], kValidList);
    expectOnlyReads();
}

/// A legacy read that fails at boot is imported at a later tick.
// uses-cert: stamp GOLD 09A7-EB6D-B2A6-0256
TEST_F(NvsLegacyFixture, TheReloaderImportsAfterAFailedRead)
{
    save(kValidList);
    station_test::FakeKeyValueStore flash;
    svc::StationStore store{flash};
    svc::StationMigration migration{flash, legacy_, store};
    svc_shell::StationReloader reloader{migration};
    nvs_.state.faults.get = boot_shell_test::kEspErrNvsFailed;
    reloader.tick(services_shell_test::kStartMs);
    EXPECT_EQ(migration.report().outcome, svc::LegacyMigration::Retry);

    nvs_.state.faults.get = boot_shell::kEspOk;
    reloader.tick(services_shell_test::kRetryMs);

    EXPECT_EQ(migration.report().outcome, svc::LegacyMigration::Imported);
    EXPECT_EQ(store.list().size(), 2);
}
