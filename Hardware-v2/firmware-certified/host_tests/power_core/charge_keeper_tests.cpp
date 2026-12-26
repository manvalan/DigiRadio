// uses-cert: stamp-file GOLD A9B5-5BB6-EB63-2BE8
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
// uses-cert: stamp GOLD DCAB-932B-0393-8ED7
std::optional<power::FaultReading> healthy()
{
    return power::FaultReading{};
}

/// The faults of a charger that reports this present byte.
// uses-cert: stamp GOLD E55D-6A37-7C73-3D95
std::optional<power::FaultReading> present(power::ChargerByte raw)
{
    return power::FaultReading{{}, power::FaultSet{raw}};
}

/// A keeper over a charger left as the start-up leaves it.
// uses-cert: stamp GOLD C1D8-D470-7650-A448
struct KeeperRig {
    // uses-cert: stamp GOLD 2F7D-A9F2-3375-204F
    explicit KeeperRig(const platform::PlatformResult<power::StartupReport>&
                           boot = power::StartupReport{})
        : keeper{{charger, fitment, power::ChargeSafety::fromBoot(boot),
                  *power::ChargeLimit::make(power::kMaxCharge), &gauge}}
    {
        (void)charger.configureSafeCharge(
            *power::ChargeLimit::make(power::kMaxCharge));
    }

    /// True when the charger is told to charge.
    // uses-cert: stamp GOLD EF8F-1107-4A69-ED42
    bool charging()
    {
        return (bus.byteAt(power::kRegPowerOnConfig)
                & power_test::kExpectedChargeEnableBit) != 0;
    }

    power_test::RecordingI2cBus bus;
    power::Bq25896 charger{bus};
    power_test::FakeBatteryFitment fitment;
    power::GaugeAtStart gauge;
    power::ChargeKeeper keeper;
};

/// Expects the error and a charger that does not charge.
// uses-cert: stamp GOLD B266-308C-A31A-B442
void expectRefusal(KeeperRig& rig, PlatformError error)
{
    rig.fitment.value = BatteryFitted::Yes;
    const auto status = rig.keeper.tick(healthy(), kStart);
    ASSERT_FALSE(status.has_value());
    EXPECT_EQ(status.error(), error);
    EXPECT_FALSE(rig.charging());
}

}  // namespace

// uses-cert: stamp GOLD 83EF-0B00-6F04-029F
TEST(ChargeKeeper, DoesNotChargeAnUndeclaredBattery)
{
    KeeperRig rig;
    const auto writes = rig.bus.writes().size();
    ASSERT_TRUE(rig.keeper.tick(healthy(), kStart).has_value());
    EXPECT_FALSE(rig.charging());
    EXPECT_EQ(rig.bus.writes().size(), writes);
}

// uses-cert: stamp GOLD 94A1-480D-966E-0BAC
TEST(ChargeKeeper, HoldsAsUnmanagedWhenTheGaugeNeverAnswered)
{
    KeeperRig rig;
    rig.fitment.value = BatteryFitted::Yes;
    rig.gauge.observe(power::GaugePresence::Absent,
                      core::Instant<core::ms>{power::kGaugeStartWindow});
    ASSERT_TRUE(rig.keeper.tick(healthy(), kStart).has_value());
    EXPECT_FALSE(rig.charging());
    EXPECT_EQ(rig.keeper.decision().reason, ChargeHoldReason::Unmanaged);
    EXPECT_EQ(rig.keeper.decision().state, ChargeState::Off);
}

// uses-cert: stamp GOLD 31A7-3D81-4DAB-9C9E
TEST(ChargeKeeper, IsNotUnmanagedWhileTheGaugeIsAwaited)
{
    KeeperRig rig;
    rig.fitment.value = BatteryFitted::Yes;
    ASSERT_TRUE(rig.keeper.tick(healthy(), kStart).has_value());
    EXPECT_EQ(rig.keeper.decision().reason, ChargeHoldReason::None);
}

// uses-cert: stamp GOLD 612D-B32D-D90B-50FB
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

// uses-cert: stamp GOLD 0D7B-B9F3-2FE4-440D
TEST(ChargeKeeper, WritesNothingWhileTheChargerAlreadyAgrees)
{
    KeeperRig rig;
    rig.fitment.value = BatteryFitted::Yes;
    ASSERT_TRUE(rig.keeper.tick(healthy(), kStart).has_value());
    const auto writes = rig.bus.writes().size();
    ASSERT_TRUE(rig.keeper.tick(healthy(), kStart).has_value());
    EXPECT_EQ(rig.bus.writes().size(), writes);
}

// uses-cert: stamp GOLD 0E15-6178-1B70-9A23
TEST(ChargeKeeper, StopsTheChargeWhenTheDeclarationIsWithdrawn)
{
    KeeperRig rig;
    rig.fitment.value = BatteryFitted::Yes;
    ASSERT_TRUE(rig.keeper.tick(healthy(), kStart).has_value());
    rig.fitment.value = BatteryFitted::No;
    ASSERT_TRUE(rig.keeper.tick(healthy(), kStart).has_value());
    EXPECT_FALSE(rig.charging());
}

// uses-cert: stamp GOLD 8EBD-536A-37B5-D3C0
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

// uses-cert: stamp GOLD 4172-68A3-E30E-8C76
TEST(ChargeKeeper, NeverChargesAResetChargerThatTakesNoWrites)
{
    KeeperRig rig;
    rig.bus.setByte(power::kRegChargeCurrent, power_test::kResetChargeByte);
    rig.bus.inject({.stuckWrite = power::kRegChargeCurrent});
    expectRefusal(rig, PlatformError::Driver);
    EXPECT_EQ(rig.keeper.decision().reason,
              power::ChargeHoldReason::UnsafeSession);
}

// uses-cert: stamp GOLD 801C-8B21-7BC5-6B8B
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

// uses-cert: stamp GOLD BECD-D039-0832-6E16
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

// uses-cert: stamp GOLD C74E-4FB9-3D28-BD67
TEST(ChargeKeeper, TurnsARunningWatchdogOffAgain)
{
    KeeperRig rig;
    rig.bus.setByte(power::kRegTimerControl, power_test::kResetTimerByte);
    rig.fitment.value = BatteryFitted::Yes;
    ASSERT_TRUE(rig.keeper.tick(healthy(), kStart).has_value());
    EXPECT_EQ(rig.bus.byteAt(power::kRegTimerControl),
              power_test::kSafeTimerByte);
}

// uses-cert: stamp GOLD 4561-E7F7-33CB-AE87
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

// uses-cert: stamp GOLD B2EC-4C11-DC0B-74BD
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

// uses-cert: stamp GOLD 6DF3-5A7D-4594-95C8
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

// uses-cert: stamp GOLD 0651-7F17-A026-E040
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

// uses-cert: stamp GOLD D8FB-2203-333C-4FA3
TEST(ChargeKeeper, NeverChargesWithAnUnreadableCurrent)
{
    KeeperRig rig;
    rig.bus.inject({.refusedRead = power::kRegChargeCurrent});
    expectRefusal(rig, PlatformError::Nack);
}

// uses-cert: stamp GOLD E4C8-A68B-7A0C-DFC7
TEST(ChargeKeeper, ReportsAChargeBitThatDoesNotStick)
{
    KeeperRig rig;
    rig.bus.inject({.stuckWrite = power::kRegPowerOnConfig});
    expectRefusal(rig, PlatformError::Driver);
}

// uses-cert: stamp GOLD 49B6-715B-3D05-9ECD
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

// uses-cert: stamp GOLD FE62-97AF-15B9-7BC9
TEST(ChargeKeeper, KeepsTheStartUpErrorWhenTheChargeCannotBeTurnedOff)
{
    KeeperRig rig{std::unexpected(PlatformError::Busy)};
    rig.bus.setByte(power::kRegPowerOnConfig, power_test::kResetConfigByte);
    rig.bus.inject({.stuckWrite = power::kRegPowerOnConfig});
    const auto status = rig.keeper.tick(healthy(), kStart);
    ASSERT_FALSE(status.has_value());
    EXPECT_EQ(status.error(), PlatformError::Busy);
}

// uses-cert: stamp GOLD F9D0-C25A-2879-0E6A
TEST(ChargeKeeper, KnowsNothingOfTheChargeBeforeTheFirstRound)
{
    KeeperRig rig;
    EXPECT_EQ(rig.keeper.decision().state, ChargeState::Unknown);
}

// uses-cert: stamp GOLD 2799-950B-B2FD-3746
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

// uses-cert: stamp GOLD 7E03-23BF-5334-0130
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

// uses-cert: stamp GOLD 8BD9-9D69-E147-AAD1
TEST(ChargeKeeper, TakesFaultsThatCouldNotBeReadAsAFault)
{
    KeeperRig rig;
    rig.fitment.value = BatteryFitted::Yes;
    ASSERT_TRUE(rig.keeper.tick(std::nullopt, kStart));
    EXPECT_FALSE(rig.charging());
    EXPECT_EQ(rig.keeper.decision().reason, ChargeHoldReason::Fault);
}

// uses-cert: stamp GOLD ED04-157F-9563-3B31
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

// uses-cert: stamp GOLD B0C7-1F8E-59E5-3F07
TEST(ChargeKeeper, ReportsAnUnknownChargeThatCannotBeSet)
{
    KeeperRig rig;
    rig.fitment.value = BatteryFitted::Yes;
    rig.bus.inject({.stuckWrite = power::kRegPowerOnConfig});
    EXPECT_FALSE(rig.keeper.tick(healthy(), kStart));
    EXPECT_EQ(rig.keeper.decision().state, ChargeState::Unknown);
}

// uses-cert: stamp GOLD 8215-5013-F6B0-C27E
TEST(ChargeKeeper, NamesAFailedStartUpBeforeAnythingElse)
{
    KeeperRig rig{std::unexpected(PlatformError::Busy)};
    rig.fitment.value = BatteryFitted::Yes;
    EXPECT_FALSE(rig.keeper.tick(healthy(), kStart));
    EXPECT_EQ(rig.keeper.decision().reason, ChargeHoldReason::UnsafeSession);
}
