// uses-cert: stamp-file GOLD A793-610E-8A3A-854B
/// @file
/// Host tests of the charge enable that follows the declared battery.

#include <algorithm>

#include <gtest/gtest.h>

#include "fake_battery_fitment.hpp"
#include "power/bq25896_registers.hpp"
#include "power/charge_keeper.hpp"
#include "power_core_test_constants.hpp"
#include "recording_i2c_bus.hpp"

namespace {

using platform::PlatformError;
using power::BatteryFitted;

/// A keeper over a charger left as the start-up leaves it.
// uses-cert: stamp GOLD FC47-EE95-BF1B-9C3C
struct KeeperRig {
    // uses-cert: stamp GOLD C674-C66C-8881-9F04
    explicit KeeperRig(const platform::PlatformResult<power::StartupReport>&
                           boot = power::StartupReport{})
        : keeper{{charger, fitment, power::ChargeSafety::fromBoot(boot)}}
    {
        (void)charger.configureSafeCharge(
            *power::ChargeLimit::fromMilliamps(power::kMaxChargeMa));
    }

    /// True when the charger is told to charge.
    // uses-cert: stamp GOLD 58EF-EBBE-EE45-237F
    bool charging()
    {
        return (bus.byteAt(power::kRegPowerOnConfig)
                & power_test::kExpectedChargeEnableBit) != 0;
    }

    power_test::RecordingI2cBus bus;
    power::Bq25896 charger{bus};
    power_test::FakeBatteryFitment fitment;
    power::ChargeKeeper keeper;
};

/// Expects the error and a charger that does not charge.
// uses-cert: stamp GOLD DE0A-5D22-6270-EAD5
void expectRefusal(KeeperRig& rig, PlatformError error)
{
    rig.fitment.value = BatteryFitted::Yes;
    const auto status = rig.keeper.tick();
    ASSERT_FALSE(status.has_value());
    EXPECT_EQ(status.error(), error);
    EXPECT_FALSE(rig.charging());
}

}  // namespace

// uses-cert: stamp GOLD CF07-7291-EE7A-D5EA
TEST(ChargeKeeper, DoesNotChargeAnUndeclaredBattery)
{
    KeeperRig rig;
    const auto writes = rig.bus.writes().size();
    ASSERT_TRUE(rig.keeper.tick().has_value());
    EXPECT_FALSE(rig.charging());
    EXPECT_EQ(rig.bus.writes().size(), writes);
}

// uses-cert: stamp GOLD 40EF-C108-742A-0170
TEST(ChargeKeeper, ChargesADeclaredBatteryWithinTheLimit)
{
    KeeperRig rig;
    rig.fitment.value = BatteryFitted::Yes;
    ASSERT_TRUE(rig.keeper.tick().has_value());
    EXPECT_TRUE(rig.charging());
    EXPECT_EQ(rig.bus.byteAt(power::kRegChargeCurrent),
              power_test::kSafeChargeByte);
    EXPECT_EQ(rig.bus.writes().front().reg, power::kRegChargeCurrent);
}

// uses-cert: stamp GOLD A5A2-10E5-1B3C-F436
TEST(ChargeKeeper, WritesNothingWhileTheChargerAlreadyAgrees)
{
    KeeperRig rig;
    rig.fitment.value = BatteryFitted::Yes;
    ASSERT_TRUE(rig.keeper.tick().has_value());
    const auto writes = rig.bus.writes().size();
    ASSERT_TRUE(rig.keeper.tick().has_value());
    EXPECT_EQ(rig.bus.writes().size(), writes);
}

// uses-cert: stamp GOLD 6B64-541D-C225-A19D
TEST(ChargeKeeper, StopsTheChargeWhenTheDeclarationIsWithdrawn)
{
    KeeperRig rig;
    rig.fitment.value = BatteryFitted::Yes;
    ASSERT_TRUE(rig.keeper.tick().has_value());
    rig.fitment.value = BatteryFitted::No;
    ASSERT_TRUE(rig.keeper.tick().has_value());
    EXPECT_FALSE(rig.charging());
}

// uses-cert: stamp GOLD 6426-D6B5-6BF8-5723
TEST(ChargeKeeper, NeverChargesAboveTheLimit)
{
    KeeperRig rig;
    rig.bus.setByte(power::kRegChargeCurrent, power_test::kResetChargeByte);
    rig.bus.setByte(power::kRegPowerOnConfig, power_test::kResetConfigByte);
    expectRefusal(rig, PlatformError::Driver);
}

// uses-cert: stamp GOLD 6BB0-F00E-52F4-0317
TEST(ChargeKeeper, ChargesAtTheLimitCodeAndRefusesTheNextOne)
{
    KeeperRig rig;
    rig.bus.setByte(power::kRegChargeCurrent,
                    power_test::kExpectedMaxChargeCode);
    rig.fitment.value = BatteryFitted::Yes;
    ASSERT_TRUE(rig.keeper.tick().has_value());
    ASSERT_TRUE(rig.charging());
    rig.bus.setByte(power::kRegChargeCurrent,
                    power_test::kAboveMaxChargeCode);
    expectRefusal(rig, PlatformError::Driver);
}

// uses-cert: stamp GOLD 4B7A-76C3-2E7A-F7D1
TEST(ChargeKeeper, FindsTheChargeOffRightAfterAFailedStartUp)
{
    KeeperRig rig;
    rig.bus.inject({.chargeBackAfterWrite = power::kRegTimerControl});
    const auto report = rig.charger.configureSafeCharge(
        *power::ChargeLimit::fromMilliamps(power::kMaxChargeMa));
    ASSERT_FALSE(report.has_value());
    EXPECT_FALSE(rig.charging());
    rig.bus.inject({});
    ASSERT_TRUE(rig.keeper.tick().has_value());
    EXPECT_FALSE(rig.charging());
}

// uses-cert: stamp GOLD 3789-03EB-E6AE-063F
TEST(ChargeKeeper, NeverChargesWithTheWatchdogRunning)
{
    KeeperRig rig;
    rig.bus.setByte(power::kRegTimerControl, power_test::kResetTimerByte);
    expectRefusal(rig, PlatformError::Driver);
}

// uses-cert: stamp GOLD 1F37-811C-92ED-DF22
TEST(ChargeKeeper, NeverChargesWithAnUnreadableCurrent)
{
    KeeperRig rig;
    rig.bus.inject({.refusedRead = power::kRegChargeCurrent});
    expectRefusal(rig, PlatformError::Nack);
}

// uses-cert: stamp GOLD 1E3C-754B-AFB6-CEE3
TEST(ChargeKeeper, ReportsAChargeBitThatDoesNotStick)
{
    KeeperRig rig;
    rig.bus.inject({.stuckWrite = power::kRegPowerOnConfig});
    expectRefusal(rig, PlatformError::Driver);
}

// uses-cert: stamp GOLD 89EF-A5D5-9BAB-86C9
TEST(ChargeKeeper, NeverEnablesTheChargeAfterAFailedStartUp)
{
    KeeperRig rig{std::unexpected(PlatformError::Busy)};
    rig.bus.setByte(power::kRegPowerOnConfig, power_test::kResetConfigByte);
    const auto before = rig.bus.writes().size();
    expectRefusal(rig, PlatformError::Busy);
    ASSERT_TRUE(rig.keeper.tick().error() == PlatformError::Busy);
    ASSERT_EQ(rig.bus.writes().size(), before + 1);
    EXPECT_EQ(rig.bus.writes().back().reg, power::kRegPowerOnConfig);
    EXPECT_EQ(rig.bus.writes().back().value
                  & power_test::kExpectedChargeEnableBit,
              0);
}

// uses-cert: stamp GOLD 2220-6BF1-4AEE-291B
TEST(ChargeKeeper, KeepsTheStartUpErrorWhenTheChargeCannotBeTurnedOff)
{
    KeeperRig rig{std::unexpected(PlatformError::Busy)};
    rig.bus.setByte(power::kRegPowerOnConfig, power_test::kResetConfigByte);
    rig.bus.inject({.stuckWrite = power::kRegPowerOnConfig});
    const auto status = rig.keeper.tick();
    ASSERT_FALSE(status.has_value());
    EXPECT_EQ(status.error(), PlatformError::Busy);
}
