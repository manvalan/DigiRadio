// uses-cert: stamp-file GOLD B947-F760-4BCB-78E1
/// @file
/// Host tests of the preference stored in NVS.

#include <string>

#include <gtest/gtest.h>

#include "boot_shell/esp_constants.hpp"
#include "command_key_for_tests.hpp"
#include "fake_esp_nvs_api.hpp"
#include "power_shell/nvs_analog_preference.hpp"

namespace {

using platform::CommandSource;
using platform::PlatformError;
using power::AutoPreference;
using power_shell::NvsAnalogPreference;

/// Where the preference lives in the fake.
const std::string kStoredKey{"platform/analog_auto"};

/// A command token from the source.
// uses-cert: stamp GOLD 01FE-FF8A-5C2E-12D3
platform::ExplicitCommand from(CommandSource source)
{
    return platform::CommandAuthority::fromCommand(
        platform_test::CommandKeyForTests::make(), source);
}

/// A store over the fake NVS.
// uses-cert: stamp GOLD 46DD-E035-4CAF-FE8F
struct StoreRig {
    boot_shell_test::FakeEspNvsApi nvs;
    NvsAnalogPreference store{nvs};
};

}  // namespace

// uses-cert: stamp GOLD B65A-A9DF-4349-B6ED
TEST(NvsAnalogPreference, NothingStoredIsOffAndReadingWritesNothing)
{
    const StoreRig rig;

    EXPECT_EQ(rig.store.read(), AutoPreference::Off);
    EXPECT_EQ(rig.store.current(), AutoPreference::Off);

    EXPECT_EQ(rig.nvs.state.counts.writes, 0);
    EXPECT_TRUE(rig.nvs.state.openSessions.empty());
}

// uses-cert: stamp GOLD 025C-56B3-066C-1E27
TEST(NvsAnalogPreference, AMissingNamespaceIsOff)
{
    StoreRig rig;
    rig.nvs.state.faults.open = boot_shell::kEspErrNvsNotFound;

    EXPECT_EQ(rig.store.read(), AutoPreference::Off);
}

// uses-cert: stamp GOLD 0322-A83F-A595-D4D8
TEST(NvsAnalogPreference, AnUnreadableStorageIsOffAndReported)
{
    StoreRig rig;
    rig.nvs.state.stored[kStoredKey] = power_shell::kStoredAutoOn;
    rig.nvs.state.faults.get = boot_shell::kEspFail;

    EXPECT_EQ(rig.store.current(), AutoPreference::Off);
    EXPECT_EQ(rig.store.read().error(), PlatformError::Driver);
    rig.nvs.state.faults.open = boot_shell::kEspFail;
    EXPECT_EQ(rig.store.read().error(), PlatformError::Driver);
}

// uses-cert: stamp GOLD 8317-25A2-AEFE-9389
TEST(NvsAnalogPreference, OnlyTheOnByteMeansOn)
{
    EXPECT_EQ(power_shell::preferenceOf(1), AutoPreference::On);
    EXPECT_EQ(power_shell::preferenceOf(0), AutoPreference::Off);
    EXPECT_EQ(power_shell::preferenceOf(2), AutoPreference::Off);
}

// uses-cert: stamp GOLD 5F07-0D85-6E6C-A1CC
TEST(NvsAnalogPreference, APersonOverHttpStoresAndRemovesIt)
{
    StoreRig rig;
    const auto http = from(CommandSource::Http);

    ASSERT_TRUE(rig.store.set(http, AutoPreference::On).has_value());
    EXPECT_EQ(rig.nvs.state.stored.at(kStoredKey), 1);
    EXPECT_EQ(rig.store.current(), AutoPreference::On);
    ASSERT_TRUE(rig.store.set(http, AutoPreference::Off).has_value());

    EXPECT_EQ(rig.store.current(), AutoPreference::Off);
    EXPECT_TRUE(rig.nvs.state.openSessions.empty());
}

// uses-cert: stamp GOLD 1966-8E21-0A9A-84BF
TEST(NvsAnalogPreference, BleRemovesItButNeverSetsIt)
{
    StoreRig rig;
    const auto ble = from(CommandSource::Ble);

    EXPECT_EQ(rig.store.set(ble, AutoPreference::On).error(),
              PlatformError::Denied);
    EXPECT_EQ(rig.nvs.state.counts.writes, 0);
    EXPECT_TRUE(rig.store.set(ble, AutoPreference::Off).has_value());
}

// uses-cert: stamp GOLD A9C0-E6A0-1E3B-EB1C
TEST(NvsAnalogPreference, APersonAtTheButtonStoresIt)
{
    StoreRig rig;
    const auto button = from(CommandSource::Button);

    ASSERT_TRUE(rig.store.set(button, AutoPreference::On).has_value());
    EXPECT_EQ(rig.store.current(), AutoPreference::On);
    ASSERT_TRUE(rig.store.set(button, AutoPreference::Off).has_value());

    EXPECT_EQ(rig.store.current(), AutoPreference::Off);
}

// uses-cert: stamp GOLD 6E48-227F-D2E4-CA6D
TEST(NvsAnalogPreference, APresetOrAlarmTokenChangesNothing)
{
    StoreRig rig;
    for (const auto source :
         {CommandSource::UserPreset, CommandSource::Alarm}) {
        for (const auto value : {AutoPreference::On, AutoPreference::Off}) {
            EXPECT_EQ(rig.store.set(from(source), value).error(),
                      PlatformError::Denied);
        }
    }
    EXPECT_EQ(rig.nvs.state.counts.writes, 0);
}

// uses-cert: stamp GOLD 718A-32CB-72DB-0449
TEST(NvsAnalogPreference, EveryWriteFailureIsReportedAndTheSessionClosed)
{
    StoreRig rig;
    const auto http = from(CommandSource::Http);
    auto& faults = rig.nvs.state.faults;
    for (auto* const fault : {&faults.commit, &faults.set, &faults.open}) {
        *fault = boot_shell::kEspFail;
        EXPECT_EQ(rig.store.set(http, AutoPreference::On).error(),
                  PlatformError::Driver);
    }
    EXPECT_TRUE(rig.nvs.state.openSessions.empty());
}
