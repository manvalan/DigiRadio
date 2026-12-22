// uses-cert: stamp-file GOLD 76A2-2046-68D2-575C
/// @file
/// Host tests of the MAX17048 fuel gauge and of its diagnostic verdict.

#include <gtest/gtest.h>

#include "fake_i2c_bus.hpp"
#include "platform/board_constants.hpp"
#include "power/max17048.hpp"
#include "power/max17048_registers.hpp"
#include "power_core_test_constants.hpp"
#include "recording_i2c_bus.hpp"

namespace {

using platform::PlatformError;
using power::GaugeReason;
using power::GaugeState;
using power::Verdict;
using power_test::RecordingI2cBus;

/// Gives the bus a gauge holding the test voltage, charge and version.
// uses-cert: stamp GOLD AD05-7E49-A59B-6025
void addGauge(RecordingI2cBus& bus)
{
    bus.setBytes(platform::kAddrMax17048, power::kRegVcell,
                 {power_test::kVcellHighByte, power_test::kVcellLowByte});
    bus.setBytes(platform::kAddrMax17048, power::kRegSoc,
                 {power_test::kSocHighByte, power_test::kSocLowByte});
    bus.setBytes(platform::kAddrMax17048, power::kRegVersion,
                 {power_test::kVersionHighByte,
                  power_test::kVersionLowByte});
}

/// Reads the gauge on the bus once.
// uses-cert: stamp GOLD 2AF5-EFBD-1F89-628A
platform::PlatformResult<power::GaugeReading> readGauge(
    platform::II2cBus& bus)
{
    power::Max17048 gauge{bus};
    return gauge.read();
}

/// Expects a failed verdict for the reason.
// uses-cert: stamp GOLD 57FA-C2AA-E368-3020
void expectFail(
    const platform::PlatformResult<power::GaugeReading>& reading,
    GaugeReason reason)
{
    const power::GaugeVerdict verdict = power::diagVerdict(reading);
    EXPECT_EQ(verdict.verdict, Verdict::Fail);
    EXPECT_EQ(verdict.reason, reason);
}

/// Expects the read to have failed with the error.
// uses-cert: stamp GOLD CAD1-8423-E016-6F02
void expectError(
    const platform::PlatformResult<power::GaugeReading>& reading,
    PlatformError error)
{
    ASSERT_FALSE(reading.has_value());
    EXPECT_EQ(reading.error(), error);
}

/// Expects a refused read of one gauge register to be a bus error.
// uses-cert: stamp GOLD 0598-2C2C-E2DF-2309
void expectRefusedRegister(std::uint8_t reg)
{
    RecordingI2cBus bus;
    addGauge(bus);
    bus.inject({.refusedRead = power::ChargerRegister{reg}});
    const auto reading = readGauge(bus);
    expectError(reading, PlatformError::Nack);
    expectFail(reading, GaugeReason::BusError);
}

/// Expects a one-byte answer of the register not to be believed.
// uses-cert: stamp GOLD 9E0F-9226-193D-266A
void expectShortRegister(std::uint8_t reg)
{
    RecordingI2cBus bus;
    addGauge(bus);
    bus.setBytes(platform::kAddrMax17048, reg,
                 {power_test::kVersionHighByte});
    const auto reading = readGauge(bus);
    expectError(reading, PlatformError::Driver);
    expectFail(reading, GaugeReason::BusError);
}

/// Expects a failed VCELL read with the error to be a bus error.
// uses-cert: stamp GOLD 694B-89A6-208C-F8D3
void expectBusErrorOnVoltage(PlatformError error)
{
    RecordingI2cBus bus;
    addGauge(bus);
    bus.inject({.refusedRead = power::ChargerRegister{power::kRegVcell},
                .readError = error});
    const auto reading = readGauge(bus);
    expectError(reading, error);
    expectFail(reading, GaugeReason::BusError);
}

}  // namespace

// uses-cert: stamp GOLD 7CB3-0CE2-DCE9-DC2D
TEST(Max17048, ReadsVoltageAndChargeOfAPresentGauge)
{
    RecordingI2cBus bus;
    addGauge(bus);
    const auto reading = readGauge(bus);
    ASSERT_TRUE(reading.has_value());
    EXPECT_EQ(reading->state, GaugeState::Present);
    EXPECT_EQ(reading->level.millivolts, power_test::kExpectedCellMv);
    EXPECT_EQ(reading->level.percentTimes256,
              power_test::kExpectedPercentTimes256);
}

// uses-cert: stamp GOLD C87B-EAC9-1108-CDED
TEST(Max17048, PresentGaugePassesTheDiagnostic)
{
    RecordingI2cBus bus;
    addGauge(bus);
    const power::GaugeVerdict verdict = power::diagVerdict(readGauge(bus));
    EXPECT_EQ(verdict.verdict, Verdict::Pass);
    EXPECT_EQ(verdict.reason, GaugeReason::None);
}

// uses-cert: stamp GOLD 7FE2-4A4B-D5EA-85DD
TEST(Max17048, FullScaleVoltageDoesNotOverflow)
{
    RecordingI2cBus bus;
    addGauge(bus);
    bus.setBytes(platform::kAddrMax17048, power::kRegVcell,
                 {power_test::kVcellFullByte, power_test::kVcellFullByte});
    const auto reading = readGauge(bus);
    ASSERT_TRUE(reading.has_value());
    EXPECT_EQ(reading->level.millivolts, power_test::kExpectedFullScaleMv);
}

// uses-cert: stamp GOLD 645E-20C9-86D1-F8E7
TEST(Max17048, AbsentGaugeIsAnExplicitStateThatFails)
{
    platform_test::FakeI2cBus bus;
    const auto reading = readGauge(bus);
    ASSERT_TRUE(reading.has_value());
    EXPECT_EQ(reading->state, GaugeState::Absent);
    EXPECT_EQ(reading->level.millivolts, 0U);
    EXPECT_EQ(reading->level.percentTimes256, 0U);
    EXPECT_EQ(bus.calls().size(), 1U);
    expectFail(reading, GaugeReason::Absent);
}

// uses-cert: stamp GOLD CB10-EF4A-3B3E-9541
TEST(Max17048, TimeoutOfTheProbeIsABusError)
{
    platform_test::FakeI2cBus bus;
    bus.addDevice(platform::kAddrMax17048);
    bus.failNext(PlatformError::Timeout);
    const auto reading = readGauge(bus);
    expectError(reading, PlatformError::Timeout);
    expectFail(reading, GaugeReason::BusError);
}

// uses-cert: stamp GOLD 58D9-0039-76F0-9F82
TEST(Max17048, ZeroVersionIsNotBelieved)
{
    platform_test::FakeI2cBus bus;
    bus.addDevice(platform::kAddrMax17048);
    const auto reading = readGauge(bus);
    expectError(reading, PlatformError::WrongDevice);
    expectFail(reading, GaugeReason::NotAGauge);
}

// uses-cert: stamp GOLD 8E2C-5A45-D5CB-E509
TEST(Max17048, AnotherVersionFamilyIsNotBelieved)
{
    RecordingI2cBus bus;
    addGauge(bus);
    bus.setBytes(platform::kAddrMax17048, power::kRegVersion,
                 {power_test::kVersionHighByte,
                  power_test::kOtherVersionLowByte});
    const auto reading = readGauge(bus);
    expectError(reading, PlatformError::WrongDevice);
    expectFail(reading, GaugeReason::NotAGauge);
}

// uses-cert: stamp GOLD 72AE-3EC1-38E4-5E63
TEST(Max17048, ShortVersionIsNotBelieved)
{
    expectShortRegister(power::kRegVersion);
}

// uses-cert: stamp GOLD 73DA-FDE7-0964-DBA9
TEST(Max17048, ShortVoltageIsNotBelieved)
{
    expectShortRegister(power::kRegVcell);
}

// uses-cert: stamp GOLD 924E-9B69-FFE1-93A3
TEST(Max17048, ShortChargeIsNotBelieved)
{
    expectShortRegister(power::kRegSoc);
}

// uses-cert: stamp GOLD F8DD-A186-712A-3A15
TEST(Max17048, RefusedVersionReadIsABusError)
{
    expectRefusedRegister(power::kRegVersion);
}

// uses-cert: stamp GOLD 510B-6D30-B5F8-7361
TEST(Max17048, RefusedVoltageReadIsABusError)
{
    expectRefusedRegister(power::kRegVcell);
}

// uses-cert: stamp GOLD 3466-3F10-B7B1-D9A3
TEST(Max17048, RefusedChargeReadIsABusError)
{
    expectRefusedRegister(power::kRegSoc);
}

// uses-cert: stamp GOLD 91ED-0FE3-F35C-056A
TEST(Max17048, DriverErrorOfTheVoltageReadIsABusError)
{
    expectBusErrorOnVoltage(PlatformError::Driver);
}

// uses-cert: stamp GOLD 13FA-525D-1F9A-D150
TEST(Max17048, TimeoutOfTheVoltageReadIsABusError)
{
    expectBusErrorOnVoltage(PlatformError::Timeout);
}
