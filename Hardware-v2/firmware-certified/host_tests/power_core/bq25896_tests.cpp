// uses-cert: stamp-file GOLD 9EAD-170C-FA3C-C74A
/// @file
/// Host tests of the safe charge configuration of the BQ25896.

#include <algorithm>

#include <gtest/gtest.h>

#include "fake_i2c_bus.hpp"
#include "power/bq25896.hpp"
#include "power/bq25896_registers.hpp"
#include "power_core_test_constants.hpp"
#include "recording_i2c_bus.hpp"

namespace {

using platform::PlatformError;
using power_test::BusFaults;
using power_test::RecordingI2cBus;

/// Runs the safe configuration with the highest current the board allows.
// uses-cert: stamp GOLD 7666-86CB-832F-B828
platform::PlatformResult<power::StartupReport> configure(
    platform::II2cBus& bus)
{
    const auto limit =
        power::ChargeLimit::fromMilliamps(power::kMaxChargeMa);
    power::Bq25896 charger{bus};
    return charger.configureSafeCharge(*limit);
}

/// True when every write to REG04 asked at most for 1024 mA.
// uses-cert: stamp GOLD 7AA1-9A62-5963-74A4
bool chargeWritesAreSafe(const RecordingI2cBus& bus)
{
    return std::ranges::all_of(bus.writes(), [](const auto& write) {
        return write.reg != power::kRegChargeCurrent ||
               (write.value & power::kIchgMask) <=
                   power_test::kExpectedMaxChargeCode;
    });
}

/// Expects the error, and no more writes than the given number.
// uses-cert: stamp GOLD 2D3C-A0E3-7234-E9AD
void expectFailure(
    const BusFaults& faults, PlatformError error, std::size_t writes)
{
    RecordingI2cBus bus;
    bus.inject(faults);
    const auto report = configure(bus);
    ASSERT_FALSE(report.has_value());
    EXPECT_EQ(report.error(), error);
    EXPECT_EQ(bus.writes().size(), writes);
}

}  // namespace

// uses-cert: stamp GOLD A991-F1DA-5CB3-3496
TEST(Bq25896, WritesTheSafeValuesAndKeepsTheOtherBits)
{
    RecordingI2cBus bus;
    ASSERT_TRUE(configure(bus).has_value());
    EXPECT_EQ(bus.byteAt(power::kRegChargeCurrent),
              power_test::kSafeChargeByte);
    EXPECT_EQ(bus.byteAt(power::kRegTimerControl),
              power_test::kSafeTimerByte);
    EXPECT_EQ(bus.byteAt(power::kRegPowerOnConfig),
              power_test::kSafeConfigByte);
}

// uses-cert: stamp GOLD D555-CC8E-8549-881A
TEST(Bq25896, KeepsTheBitAboveTheChargeCurrent)
{
    RecordingI2cBus bus;
    bus.setByte(power::kRegChargeCurrent, power_test::kPumpxChargeByte);
    ASSERT_TRUE(configure(bus).has_value());
    EXPECT_EQ(bus.byteAt(power::kRegChargeCurrent),
              power_test::kSafePumpxChargeByte);
}

// uses-cert: stamp GOLD 4D8C-0F5A-289D-AC07
TEST(Bq25896, LimitsTheCurrentBeforeAnythingElse)
{
    RecordingI2cBus bus;
    ASSERT_TRUE(configure(bus).has_value());
    ASSERT_EQ(bus.writes().size(), power_test::kSafeWriteCount);
    EXPECT_EQ(bus.writes().front().reg, power::kRegChargeCurrent);
    EXPECT_EQ(bus.writes().back().reg, power::kRegPowerOnConfig);
    EXPECT_TRUE(chargeWritesAreSafe(bus));
}

// uses-cert: stamp GOLD 605E-438C-CD09-1EE4
TEST(Bq25896, AbsentChargerIsNackedAndNothingIsOk)
{
    platform_test::FakeI2cBus bus;
    const auto report = configure(bus);
    ASSERT_FALSE(report.has_value());
    EXPECT_EQ(report.error(), PlatformError::Nack);
    EXPECT_EQ(bus.calls().size(), 1U);
}

// uses-cert: stamp GOLD 8C22-8705-E293-6BDD
TEST(Bq25896, RefusedCurrentWriteStopsEverything)
{
    expectFailure({.refusedWrite = power::kRegChargeCurrent},
                  PlatformError::Nack, 1);
}

// uses-cert: stamp GOLD 561F-2447-1364-0D01
TEST(Bq25896, CurrentThatDoesNotStickStopsEverything)
{
    expectFailure({.stuckWrite = power::kRegChargeCurrent},
                  PlatformError::Driver, 1);
}

// uses-cert: stamp GOLD 95A3-594F-C852-A06C
TEST(Bq25896, WatchdogThatDoesNotStickStopsBeforeSysMin)
{
    expectFailure({.stuckWrite = power::kRegTimerControl},
                  PlatformError::Driver, power_test::kWritesUpToWatchdog);
}

// uses-cert: stamp GOLD 772A-8745-05A3-98C8
TEST(Bq25896, CurrentResetBeforeTheWatchdogIsOffIsNotOk)
{
    expectFailure({.expiryAfterWrite = power::kRegTimerControl},
                  PlatformError::Driver, power_test::kWritesUpToWatchdog);
}

// uses-cert: stamp GOLD B0E1-E62E-67E2-2A6D
TEST(Bq25896, ChargeEnabledAgainBeforeTheWatchdogIsOffIsNotOk)
{
    expectFailure({.chargeBackAfterWrite = power::kRegTimerControl},
                  PlatformError::Driver, power_test::kWritesUpToWatchdog);
}

// uses-cert: stamp GOLD EE50-22A5-93E1-47C8
TEST(Bq25896, SysMinThatDoesNotStickIsNotOk)
{
    RecordingI2cBus bus;
    bus.setByte(power::kRegPowerOnConfig,
                power_test::kResetChargeOffConfigByte);
    bus.inject({.stuckWrite = power::kRegPowerOnConfig});
    const auto report = configure(bus);
    ASSERT_FALSE(report.has_value());
    EXPECT_EQ(report.error(), PlatformError::Driver);
    EXPECT_EQ(bus.writes().size(), power_test::kSafeWriteCount);
}

// uses-cert: stamp GOLD 9C60-D23C-F10F-7DA6
TEST(Bq25896, DisablesTheChargeRightAfterTheCurrentAndReadsItBack)
{
    RecordingI2cBus bus;
    ASSERT_TRUE(configure(bus).has_value());
    ASSERT_GE(bus.writes().size(), power_test::kWritesUpToChargeOff);
    const auto& second = bus.writes()[1];
    EXPECT_EQ(second.reg, power::kRegPowerOnConfig);
    EXPECT_EQ(second.value & power_test::kExpectedChargeEnableBit, 0);
    EXPECT_EQ(bus.byteAt(power::kRegPowerOnConfig)
                  & power_test::kExpectedChargeEnableBit,
              0);
}

// uses-cert: stamp GOLD 4406-A79B-E91D-5D38
TEST(Bq25896, ChargeThatStaysEnabledIsNotOk)
{
    expectFailure({.stuckWrite = power::kRegPowerOnConfig},
                  PlatformError::Driver, power_test::kWritesUpToChargeOff);
}

// uses-cert: stamp GOLD 28E1-D015-389E-4BD6
TEST(Bq25896, UnreadableFaultRegisterIsNotOk)
{
    expectFailure({.refusedRead = power::kRegFault}, PlatformError::Nack,
                  power_test::kSafeWriteCount);
}

// uses-cert: stamp GOLD 6F57-BFA4-93F5-F6EC
TEST(Bq25896, ReportsAWatchdogFaultWithoutFailing)
{
    RecordingI2cBus bus;
    bus.setByte(power::kRegFault, power_test::kWatchdogFaultByte);
    const auto report = configure(bus);
    ASSERT_TRUE(report.has_value());
    EXPECT_TRUE(report->watchdogFaultSeen);
    EXPECT_EQ(report->faultRegister, power_test::kWatchdogFaultByte);
}

// uses-cert: stamp GOLD D974-A5C7-7BAB-B362
TEST(Bq25896, ReportsOtherFaultsWithoutAWatchdogFault)
{
    RecordingI2cBus bus;
    bus.setByte(power::kRegFault, power_test::kBatteryFaultByte);
    const auto report = configure(bus);
    ASSERT_TRUE(report.has_value());
    EXPECT_FALSE(report->watchdogFaultSeen);
    EXPECT_EQ(report->faultRegister, power_test::kBatteryFaultByte);
}
