// uses-cert: stamp-file GOLD 73B6-3125-1251-F435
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
// uses-cert: stamp GOLD B28F-2CD9-1D49-CB3C
platform::ExplicitCommand from(CommandSource source)
{
    return platform::CommandAuthority::fromCommand(
        platform_test::CommandKeyForTests::make(), source);
}

/// A store over the fake NVS.
// uses-cert: stamp GOLD D73E-8020-CD7F-9976
struct StoreRig {
    boot_shell_test::FakeEspNvsApi nvs;
    NvsAnalogPreference store{nvs};
};

}  // namespace

// uses-cert: stamp GOLD 3492-D8FC-8029-98AF
TEST(NvsAnalogPreference, NothingStoredIsOffAndReadingWritesNothing)
{
    const StoreRig rig;

    EXPECT_EQ(rig.store.read(), AutoPreference::Off);
    EXPECT_EQ(rig.store.current(), AutoPreference::Off);

    EXPECT_EQ(rig.nvs.state.counts.writes, 0);
    EXPECT_TRUE(rig.nvs.state.openSessions.empty());
}

// uses-cert: stamp GOLD 1C75-4EAE-746D-E0E2
TEST(NvsAnalogPreference, AMissingNamespaceIsOff)
{
    StoreRig rig;
    rig.nvs.state.faults.open = boot_shell::kEspErrNvsNotFound;

    EXPECT_EQ(rig.store.read(), AutoPreference::Off);
}

// uses-cert: stamp GOLD A999-53B4-A032-7EB8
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

// uses-cert: stamp GOLD 6D54-80A9-6B0A-74E2
TEST(NvsAnalogPreference, OnlyTheOnByteMeansOn)
{
    EXPECT_EQ(power_shell::preferenceOf(1), AutoPreference::On);
    EXPECT_EQ(power_shell::preferenceOf(0), AutoPreference::Off);
    EXPECT_EQ(power_shell::preferenceOf(2), AutoPreference::Off);
}

// uses-cert: stamp GOLD 1FAB-9029-8055-E515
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

// uses-cert: stamp GOLD 7AB1-4403-99E8-B1FE
TEST(NvsAnalogPreference, BleRemovesItButNeverSetsIt)
{
    StoreRig rig;
    const auto ble = from(CommandSource::Ble);

    EXPECT_EQ(rig.store.set(ble, AutoPreference::On).error(),
              PlatformError::Denied);
    EXPECT_EQ(rig.nvs.state.counts.writes, 0);
    EXPECT_TRUE(rig.store.set(ble, AutoPreference::Off).has_value());
}

// uses-cert: stamp GOLD 6E78-97EF-8BFB-270B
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

// uses-cert: stamp GOLD BDEB-A5AE-5631-FD0E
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
