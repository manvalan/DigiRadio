// uses-cert: stamp-file GOLD E05F-B81F-1715-5833
/// @file
/// Host tests of the charge enable that follows the declared battery.

#include <algorithm>

#include <gtest/gtest.h>

#include "fake_battery_fitment.hpp"
#include "power/bq25896_registers.hpp"
#include "power/charge_keeper.hpp"
#include "power/power_constants.hpp"
#include "power_chapter_test_constants.hpp"
#include "battery_management_test_constants.hpp"
#include "power_core_test_constants.hpp"
#include "recording_i2c_bus.hpp"

namespace {

using platform::PlatformError;
using power::BatteryFitted;
using power::ChargeHoldReason;
using power::ChargeState;
using power_test::kStart;

/// The faults of a charger that reports none.
// uses-cert: stamp GOLD 6AA5-D5C0-D08A-C9F0
std::optional<power::FaultReading> healthy()
{
    return power::FaultReading{};
}

/// The faults of a charger that reports this present byte.
// uses-cert: stamp GOLD 03D3-2AA5-B7BE-03D8
std::optional<power::FaultReading> present(power::ChargerByte raw)
{
    return power::FaultReading{{}, power::FaultSet{raw}};
}

/// A keeper over a charger left as the start-up leaves it.
// uses-cert: stamp GOLD 35A2-B18B-B646-2183
struct KeeperRig {
    // uses-cert: stamp GOLD 5029-7961-1F33-6EE2
    explicit KeeperRig(const platform::PlatformResult<power::StartupReport>&
                           boot = power::StartupReport{})
        : keeper{{charger, fitment, power::ChargeSafety::fromBoot(boot),
                  *power::ChargeLimit::make(power::kMaxCharge)}}
    {
        (void)charger.configureSafeCharge(
            *power::ChargeLimit::make(power::kMaxCharge));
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
// uses-cert: stamp GOLD F492-4E2E-DE8E-4091
void expectRefusal(KeeperRig& rig, PlatformError error)
{
    rig.fitment.value = BatteryFitted::Yes;
    const auto status = rig.keeper.tick(healthy(), kStart);
    ASSERT_FALSE(status.has_value());
    EXPECT_EQ(status.error(), error);
    EXPECT_FALSE(rig.charging());
}

}  // namespace

// uses-cert: stamp GOLD B0EE-4539-B820-8CA8
TEST(ChargeKeeper, DoesNotChargeAnUndeclaredBattery)
{
    KeeperRig rig;
    const auto writes = rig.bus.writes().size();
    ASSERT_TRUE(rig.keeper.tick(healthy(), kStart).has_value());
    EXPECT_FALSE(rig.charging());
    EXPECT_EQ(rig.bus.writes().size(), writes);
}

// uses-cert: stamp GOLD CB97-4ADC-F12C-C526
TEST(ChargeKeeper, ChargesADeclaredBatteryWithinTheLimit)
{
    KeeperRig rig;
    rig.fitment.value = BatteryFitted::Yes;
    ASSERT_TRUE(rig.keeper.tick(healthy(), kStart).has_value());
    EXPECT_TRUE(rig.charging());
    EXPECT_EQ(rig.bus.byteAt(power::kRegChargeCurrent),
              power_test::kSafeChargeByte);
    EXPECT_EQ(rig.bus.writes().front().reg, power::kRegChargeCurrent);
}

// uses-cert: stamp GOLD 1911-331C-AB44-0552
TEST(ChargeKeeper, WritesNothingWhileTheChargerAlreadyAgrees)
{
    KeeperRig rig;
    rig.fitment.value = BatteryFitted::Yes;
    ASSERT_TRUE(rig.keeper.tick(healthy(), kStart).has_value());
    const auto writes = rig.bus.writes().size();
    ASSERT_TRUE(rig.keeper.tick(healthy(), kStart).has_value());
    EXPECT_EQ(rig.bus.writes().size(), writes);
}

// uses-cert: stamp GOLD D19B-8ED9-0579-2AFA
TEST(ChargeKeeper, StopsTheChargeWhenTheDeclarationIsWithdrawn)
{
    KeeperRig rig;
    rig.fitment.value = BatteryFitted::Yes;
    ASSERT_TRUE(rig.keeper.tick(healthy(), kStart).has_value());
    rig.fitment.value = BatteryFitted::No;
    ASSERT_TRUE(rig.keeper.tick(healthy(), kStart).has_value());
    EXPECT_FALSE(rig.charging());
}

// uses-cert: stamp GOLD 19FA-D4BC-20CC-8CB0
TEST(ChargeKeeper, WritesTheLimitAgainBeforeChargingAResetCharger)
{
    KeeperRig rig;
    rig.bus.setByte(power::kRegChargeCurrent, power_test::kResetChargeByte);
    rig.bus.setByte(power::kRegPowerOnConfig, power_test::kResetConfigByte);
    const std::size_t before = rig.bus.writes().size();
    rig.fitment.value = BatteryFitted::Yes;
    ASSERT_TRUE(rig.keeper.tick(healthy(), kStart).has_value());
    const power_test::RegisterWrite first = rig.bus.writes().at(before);
    EXPECT_EQ(first.reg, power::kRegPowerOnConfig);
    EXPECT_EQ(first.value & power_test::kExpectedChargeEnableBit, 0);
    EXPECT_EQ(rig.bus.byteAt(power::kRegChargeCurrent),
              power_test::kSafeChargeByte);
    EXPECT_EQ(rig.keeper.decision().reapplied.value(), 1U);
    EXPECT_TRUE(rig.charging());
}

// uses-cert: stamp GOLD 0B3D-A633-D908-DB25
TEST(ChargeKeeper, NeverChargesAResetChargerThatTakesNoWrites)
{
    KeeperRig rig;
    rig.bus.setByte(power::kRegChargeCurrent, power_test::kResetChargeByte);
    rig.bus.inject({.stuckWrite = power::kRegChargeCurrent});
    expectRefusal(rig, PlatformError::Driver);
    EXPECT_EQ(rig.keeper.decision().reason,
              power::ChargeHoldReason::UnsafeSession);
}

// uses-cert: stamp GOLD 64AC-4F6A-0E58-6A73
TEST(ChargeKeeper, ChargesAtTheLimitCodeAndRefusesTheNextOne)
{
    KeeperRig rig;
    rig.bus.setByte(power::kRegChargeCurrent,
                    power_test::kExpectedMaxChargeCode);
    rig.fitment.value = BatteryFitted::Yes;
    ASSERT_TRUE(rig.keeper.tick(healthy(), kStart).has_value());
    ASSERT_TRUE(rig.charging());
    rig.bus.setByte(power::kRegChargeCurrent,
                    power_test::kAboveMaxChargeCode);
    ASSERT_TRUE(rig.keeper.tick(healthy(), kStart).has_value());
    EXPECT_EQ(rig.bus.byteAt(power::kRegChargeCurrent) &
                  power::kIchgMask.value(),
              power_test::kExpectedMaxChargeCode);
}

// uses-cert: stamp GOLD 2212-A668-FDE4-19DE
TEST(ChargeKeeper, FindsTheChargeOffRightAfterAFailedStartUp)
{
    KeeperRig rig;
    rig.bus.inject({.chargeBackAfterWrite = power::kRegTimerControl});
    const auto report = rig.charger.configureSafeCharge(
        *power::ChargeLimit::make(power::kMaxCharge));
    ASSERT_FALSE(report.has_value());
    EXPECT_FALSE(rig.charging());
    rig.bus.inject({});
    ASSERT_TRUE(rig.keeper.tick(healthy(), kStart).has_value());
    EXPECT_FALSE(rig.charging());
}

// uses-cert: stamp GOLD D474-EFE9-E50C-ACE2
TEST(ChargeKeeper, TurnsARunningWatchdogOffAgain)
{
    KeeperRig rig;
    rig.bus.setByte(power::kRegTimerControl, power_test::kResetTimerByte);
    rig.fitment.value = BatteryFitted::Yes;
    ASSERT_TRUE(rig.keeper.tick(healthy(), kStart).has_value());
    EXPECT_EQ(rig.bus.byteAt(power::kRegTimerControl),
              power_test::kSafeTimerByte);
}

// uses-cert: stamp GOLD C0D9-9B8A-90F8-F1BE
TEST(ChargeKeeper, AnExpiredWatchdogWritesTheConfigurationAgain)
{
    KeeperRig rig;
    rig.fitment.value = BatteryFitted::Yes;
    const power::FaultReading expired{
        power::FaultSet{power::ChargerByte{power_test::kWatchdogFaultByte}},
        power::FaultSet{}};
    ASSERT_TRUE(rig.keeper.tick(expired, kStart).has_value());
    EXPECT_EQ(rig.keeper.decision().reapplied.value(), 1U);
}

// uses-cert: stamp GOLD 16F2-3EC4-9DC4-2CDA
TEST(ChargeKeeper, RetriesAFailedStartUpOnlyAfterTheWait)
{
    KeeperRig rig{std::unexpected(PlatformError::Busy)};
    rig.fitment.value = BatteryFitted::Yes;
    ASSERT_FALSE(rig.keeper.tick(healthy(), kStart).has_value());
    const auto almost = kStart + power::kSafetyRetry -
        core::Delay<core::ms>{1};
    ASSERT_FALSE(rig.keeper.tick(healthy(), almost).has_value());
    EXPECT_EQ(rig.keeper.decision().reapplied.value(), 0U);
    ASSERT_TRUE(
        rig.keeper.tick(healthy(), kStart + power::kSafetyRetry).has_value());
    EXPECT_EQ(rig.keeper.decision().reapplied.value(), 1U);
    EXPECT_TRUE(rig.charging());
}

// uses-cert: stamp GOLD 590A-6303-92C5-3390
TEST(ChargeKeeper, TemperatureOutOfTheWindowHoldsTheChargeOnly)
{
    KeeperRig rig;
    rig.fitment.value = BatteryFitted::Yes;
    rig.keeper.noteTemperature(
        {.verdict = power::TemperatureVerdict::TooHot});
    ASSERT_TRUE(rig.keeper.tick(healthy(), kStart).has_value());
    EXPECT_FALSE(rig.charging());
    EXPECT_EQ(rig.keeper.decision().reason,
              power::ChargeHoldReason::Temperature);
    rig.keeper.noteTemperature({});
    ASSERT_TRUE(rig.keeper.tick(healthy(), kStart).has_value());
    EXPECT_TRUE(rig.charging());
}

// uses-cert: stamp GOLD 7F90-47CC-B399-5887
TEST(ChargeKeeper, AFullCellHoldsTheChargeUntilItDropsBelowTheResume)
{
    KeeperRig rig;
    rig.fitment.value = BatteryFitted::Yes;
    rig.keeper.noteCharge(power::StateOfCharge{power_test::kStopCharge});
    ASSERT_TRUE(rig.keeper.tick(healthy(), kStart).has_value());
    EXPECT_FALSE(rig.charging());
    EXPECT_EQ(rig.keeper.decision().reason, power::ChargeHoldReason::Full);
    rig.keeper.noteCharge(
        power::StateOfCharge{power_test::kBelowResumeCharge});
    ASSERT_TRUE(rig.keeper.tick(healthy(), kStart).has_value());
    EXPECT_TRUE(rig.charging());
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

// uses-cert: stamp GOLD 3701-E77F-3A49-C8E9
TEST(ChargeKeeper, NeverEnablesTheChargeAfterAFailedStartUp)
{
    KeeperRig rig{std::unexpected(PlatformError::Busy)};
    rig.bus.setByte(power::kRegPowerOnConfig, power_test::kResetConfigByte);
    const auto before = rig.bus.writes().size();
    expectRefusal(rig, PlatformError::Busy);
    ASSERT_EQ(rig.keeper.tick(healthy(), kStart).error(),
              PlatformError::Busy);
    ASSERT_EQ(rig.bus.writes().size(), before + 1);
    EXPECT_EQ(rig.bus.writes().back().reg, power::kRegPowerOnConfig);
    EXPECT_EQ(rig.bus.writes().back().value
                  & power_test::kExpectedChargeEnableBit,
              0);
}

// uses-cert: stamp GOLD 494D-66CE-8367-1BC2
TEST(ChargeKeeper, KeepsTheStartUpErrorWhenTheChargeCannotBeTurnedOff)
{
    KeeperRig rig{std::unexpected(PlatformError::Busy)};
    rig.bus.setByte(power::kRegPowerOnConfig, power_test::kResetConfigByte);
    rig.bus.inject({.stuckWrite = power::kRegPowerOnConfig});
    const auto status = rig.keeper.tick(healthy(), kStart);
    ASSERT_FALSE(status.has_value());
    EXPECT_EQ(status.error(), PlatformError::Busy);
}

// uses-cert: stamp GOLD 7250-F2EF-E532-1B56
TEST(ChargeKeeper, KnowsNothingOfTheChargeBeforeTheFirstRound)
{
    KeeperRig rig;
    EXPECT_EQ(rig.keeper.decision().state, ChargeState::Unknown);
}

// uses-cert: stamp GOLD 3679-0C1B-D31F-2FCE
TEST(ChargeKeeper, SaysWhyItHoldsTheCharge)
{
    KeeperRig rig;
    ASSERT_TRUE(rig.keeper.tick(healthy(), kStart));
    EXPECT_EQ(rig.keeper.decision().reason, ChargeHoldReason::NotFitted);
    EXPECT_EQ(rig.keeper.decision().state, ChargeState::Off);
    rig.fitment.value = BatteryFitted::Yes;
    ASSERT_TRUE(rig.keeper.tick(healthy(), kStart));
    EXPECT_EQ(rig.keeper.decision().reason, ChargeHoldReason::None);
    EXPECT_EQ(rig.keeper.decision().state, ChargeState::On);
    EXPECT_EQ(rig.keeper.decision().battery, BatteryFitted::Yes);
}

// uses-cert: stamp GOLD A131-438B-7122-A369
TEST(ChargeKeeper, StopsTheChargeAsSoonAsAFaultIsPresent)
{
    for (const auto raw : {power::kBatteryFaultBit, power::kWatchdogFaultBit,
                           power::kNtcFaultMask, power::kChargeFaultMask}) {
        KeeperRig rig;
        rig.fitment.value = BatteryFitted::Yes;
        ASSERT_TRUE(rig.keeper.tick(healthy(), kStart));
        ASSERT_TRUE(rig.charging());
        ASSERT_TRUE(rig.keeper.tick(present(raw), kStart));
        EXPECT_FALSE(rig.charging()) << int{raw.value()};
        EXPECT_EQ(rig.keeper.decision().reason, ChargeHoldReason::Fault);
    }
}

// uses-cert: stamp GOLD E510-0692-7D91-A5AB
TEST(ChargeKeeper, TakesFaultsThatCouldNotBeReadAsAFault)
{
    KeeperRig rig;
    rig.fitment.value = BatteryFitted::Yes;
    ASSERT_TRUE(rig.keeper.tick(std::nullopt, kStart));
    EXPECT_FALSE(rig.charging());
    EXPECT_EQ(rig.keeper.decision().reason, ChargeHoldReason::Fault);
}

// uses-cert: stamp GOLD FE2D-AE7A-CF92-1419
TEST(ChargeKeeper, ChargesAgainOnlyAfterTheCooling)
{
    KeeperRig rig;
    rig.fitment.value = BatteryFitted::Yes;
    ASSERT_TRUE(rig.keeper.tick(std::nullopt, kStart));
    const auto cleared = kStart + power::kPowerPoll;
    ASSERT_TRUE(rig.keeper.tick(healthy(), cleared));
    const auto end = cleared + power::kFaultCooling;
    ASSERT_TRUE(rig.keeper.tick(healthy(), end - power_test::kTick));
    EXPECT_FALSE(rig.charging());
    EXPECT_EQ(rig.keeper.decision().reason, ChargeHoldReason::FaultCooling);
    ASSERT_TRUE(rig.keeper.tick(healthy(), end));
    EXPECT_TRUE(rig.charging());
}

// uses-cert: stamp GOLD 386D-F3E2-3782-7DBC
TEST(ChargeKeeper, ReportsAnUnknownChargeThatCannotBeSet)
{
    KeeperRig rig;
    rig.fitment.value = BatteryFitted::Yes;
    rig.bus.inject({.stuckWrite = power::kRegPowerOnConfig});
    EXPECT_FALSE(rig.keeper.tick(healthy(), kStart));
    EXPECT_EQ(rig.keeper.decision().state, ChargeState::Unknown);
}

// uses-cert: stamp GOLD B407-FEE6-D288-E036
TEST(ChargeKeeper, NamesAFailedStartUpBeforeAnythingElse)
{
    KeeperRig rig{std::unexpected(PlatformError::Busy)};
    rig.fitment.value = BatteryFitted::Yes;
    EXPECT_FALSE(rig.keeper.tick(healthy(), kStart));
    EXPECT_EQ(rig.keeper.decision().reason, ChargeHoldReason::UnsafeSession);
}
