// uses-cert: stamp-file GOLD 556D-0433-E057-C954
/// @file
/// Host tests of the battery declaration stored in NVS.

#include <string>

#include <gtest/gtest.h>

#include "../instant_at.hpp"

#include "boot_shell/esp_constants.hpp"
#include "command_key_for_tests.hpp"
#include "fake_esp_nvs_api.hpp"
#include "power/bq25896_registers.hpp"
#include "power/charge_keeper.hpp"
#include "power_core_test_constants.hpp"
#include "power_shell/nvs_battery_fitment.hpp"
#include "recording_i2c_bus.hpp"

namespace {

using platform::CommandSource;
using platform::PlatformError;
using power::BatteryFitted;
using power_shell::NvsBatteryFitment;

/// Where the declaration lives in the fake.
const std::string kStoredKey{"platform/battery_fitted"};

/// A command token from the source.
// uses-cert: stamp GOLD 5835-98C3-89EE-19A8
platform::ExplicitCommand from(CommandSource source)
{
    return platform::CommandAuthority::fromCommand(
        platform_test::CommandKeyForTests::make(), source);
}

/// A store over the fake NVS.
// uses-cert: stamp GOLD A2EF-82D5-219B-52BA
struct StoreRig {
    boot_shell_test::FakeEspNvsApi nvs;
    NvsBatteryFitment store{nvs};
};

}  // namespace

// uses-cert: stamp GOLD 00F7-F272-11EE-67A5
TEST(NvsBatteryFitment, NothingStoredIsNoAndLoadingWritesNothing)
{
    StoreRig rig;

    EXPECT_TRUE(rig.store.load().has_value());

    EXPECT_EQ(rig.store.fitted(), BatteryFitted::No);
    EXPECT_EQ(rig.nvs.state.counts.writes, 0);
    EXPECT_TRUE(rig.nvs.state.openSessions.empty());
}

// uses-cert: stamp GOLD 54E2-BD3C-F9C4-5ACE
TEST(NvsBatteryFitment, AMissingNamespaceIsNo)
{
    StoreRig rig;
    rig.nvs.state.faults.open = boot_shell::kEspErrNvsNotFound;

    EXPECT_TRUE(rig.store.load().has_value());
    EXPECT_EQ(rig.store.fitted(), BatteryFitted::No);
}

// uses-cert: stamp GOLD B28B-08C9-086A-0F6C
TEST(NvsBatteryFitment, AnUnreadableStorageIsNoAndReported)
{
    StoreRig rig;
    rig.nvs.state.stored[kStoredKey] = power_shell::kStoredBatteryFitted;
    rig.nvs.state.faults.get = boot_shell::kEspFail;
    EXPECT_EQ(rig.store.load().error(), PlatformError::Driver);
    rig.nvs.state.faults.open = boot_shell::kEspFail;
    EXPECT_EQ(rig.store.load().error(), PlatformError::Driver);

    EXPECT_EQ(rig.store.fitted(), BatteryFitted::No);
    EXPECT_TRUE(rig.nvs.state.openSessions.empty());
}

// uses-cert: stamp GOLD 794D-26E4-195F-0917
TEST(NvsBatteryFitment, OnlyTheFittedByteMeansYes)
{
    EXPECT_EQ(power_shell::fitmentOf(1), BatteryFitted::Yes);
    EXPECT_EQ(power_shell::fitmentOf(0), BatteryFitted::No);
    EXPECT_EQ(power_shell::fitmentOf(2), BatteryFitted::No);
}

// uses-cert: stamp GOLD 5788-28CD-E4DD-AF63
TEST(NvsBatteryFitment, APersonOverHttpStoresItForTheNextStart)
{
    StoreRig rig;
    const auto http = from(CommandSource::Http);

    ASSERT_TRUE(rig.store.set(http, BatteryFitted::Yes).has_value());

    EXPECT_EQ(rig.nvs.state.stored.at(kStoredKey), 1);
    EXPECT_EQ(rig.store.fitted(), BatteryFitted::Yes);
    NvsBatteryFitment next{rig.nvs};
    ASSERT_TRUE(next.load().has_value());
    EXPECT_EQ(next.fitted(), BatteryFitted::Yes);
    ASSERT_TRUE(rig.store.set(http, BatteryFitted::No).has_value());
    EXPECT_EQ(rig.store.fitted(), BatteryFitted::No);
    EXPECT_TRUE(rig.nvs.state.openSessions.empty());
}

// uses-cert: stamp GOLD 5499-E4A5-9967-1978
TEST(NvsBatteryFitment, NoOtherSourceChangesIt)
{
    StoreRig rig;
    for (const auto source : {CommandSource::Ble, CommandSource::UserPreset,
                              CommandSource::Alarm}) {
        for (const auto value : {BatteryFitted::Yes, BatteryFitted::No}) {
            EXPECT_EQ(rig.store.set(from(source), value).error(),
                      PlatformError::Denied);
        }
    }
    EXPECT_EQ(rig.nvs.state.counts.writes, 0);
    EXPECT_EQ(rig.store.fitted(), BatteryFitted::No);
}

// uses-cert: stamp GOLD B800-44D1-5CD4-133B
TEST(NvsBatteryFitment, AFailedWriteIsReportedAndChangesNothing)
{
    StoreRig rig;
    const auto http = from(CommandSource::Http);
    auto& faults = rig.nvs.state.faults;
    for (auto* const fault : {&faults.commit, &faults.set, &faults.open}) {
        *fault = boot_shell::kEspFail;
        EXPECT_EQ(rig.store.set(http, BatteryFitted::Yes).error(),
                  PlatformError::Driver);
    }
    EXPECT_EQ(rig.store.fitted(), BatteryFitted::No);
    EXPECT_TRUE(rig.nvs.state.openSessions.empty());
}

// uses-cert: stamp GOLD 2860-EDD0-BEF1-33C5
TEST(NvsBatteryFitment, AStoredYesThatCannotBeReadLeavesChargingOff)
{
    StoreRig rig;
    rig.nvs.state.stored[kStoredKey] = power_shell::kStoredBatteryFitted;
    rig.nvs.state.faults.get = boot_shell::kEspFail;
    power_test::RecordingI2cBus bus;
    power::Bq25896 charger{bus};
    ASSERT_TRUE(charger
                    .configureSafeCharge(*power::ChargeLimit::make(
                        power::kMaxCharge))
                    .has_value());
    ASSERT_FALSE(rig.store.load().has_value());
    power::ChargeKeeper keeper{
        {charger, rig.store,
         power::ChargeSafety::fromBoot(power::StartupReport{}),
         *power::ChargeLimit::make(power::kMaxCharge)}};

    const auto boot = test_time::at(core::Delay<core::ms>{0});
    EXPECT_TRUE(keeper.tick(power::FaultReading{}, boot).has_value());

    EXPECT_EQ(bus.byteAt(power::kRegPowerOnConfig)
                  & power_test::kExpectedChargeEnableBit,
              0);
}
