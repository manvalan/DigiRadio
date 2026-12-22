// uses-cert: stamp-file GOLD 2FDC-492F-58D3-E534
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
using power::GaugeFault;
using power::GaugePresence;
using power_test::RecordingI2cBus;

/// Gives the bus a gauge holding the test voltage, charge and version.
// uses-cert: stamp GOLD 83D3-D3A6-FF5E-4E66
void addGauge(RecordingI2cBus& bus)
{
    bus.setBytes(platform::kAddrMax17048, power::kRegVcell.value(),
                 {power_test::kVcellHighByte, power_test::kVcellLowByte});
    bus.setBytes(platform::kAddrMax17048, power::kRegSoc.value(),
                 {power_test::kSocHighByte, power_test::kSocLowByte});
    bus.setBytes(platform::kAddrMax17048, power::kRegVersion.value(),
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
// uses-cert: stamp GOLD D962-2995-6955-C67A
void expectFail(
    const platform::PlatformResult<power::GaugeReading>& reading,
    GaugeFault expected)
{
    EXPECT_EQ(power::diagFault(reading), expected);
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
// uses-cert: stamp GOLD DCDE-9906-117B-0BAD
void expectRefusedRegister(power::GaugeRegister reg)
{
    RecordingI2cBus bus;
    addGauge(bus);
    bus.inject({.refusedRead = power::ChargerRegister{reg.value()}});
    const auto reading = readGauge(bus);
    expectError(reading, PlatformError::Nack);
    expectFail(reading, GaugeFault::BusError);
}

/// Expects a one-byte answer of the register not to be believed.
// uses-cert: stamp GOLD EE65-3188-117B-3512
void expectShortRegister(power::GaugeRegister reg)
{
    RecordingI2cBus bus;
    addGauge(bus);
    bus.setBytes(platform::kAddrMax17048, reg.value(),
                 {power_test::kVersionHighByte});
    const auto reading = readGauge(bus);
    expectError(reading, PlatformError::Driver);
    expectFail(reading, GaugeFault::BusError);
}

/// Expects a failed VCELL read with the error to be a bus error.
// uses-cert: stamp GOLD 4EB6-D3B4-5463-809A
void expectBusErrorOnVoltage(PlatformError error)
{
    RecordingI2cBus bus;
    addGauge(bus);
    const power::ChargerRegister cell{power::kRegVcell.value()};
    bus.inject({.refusedRead = cell, .readError = error});
    const auto reading = readGauge(bus);
    expectError(reading, error);
    expectFail(reading, GaugeFault::BusError);
}

}  // namespace

// uses-cert: stamp GOLD 51CF-9256-1CCC-7A75
TEST(Max17048, ReadsVoltageAndChargeOfAPresentGauge)
{
    RecordingI2cBus bus;
    addGauge(bus);
    const auto reading = readGauge(bus);
    ASSERT_TRUE(reading.has_value());
    EXPECT_EQ(reading->presence, GaugePresence::Present);
    EXPECT_EQ(reading->level->voltage.value(), power_test::kExpectedCellMv);
    EXPECT_EQ(reading->level->charge.value(),
              power_test::kExpectedPercentTimes256);
}

// uses-cert: stamp GOLD D17F-3A20-74B6-6FFD
TEST(Max17048, PresentGaugePassesTheDiagnostic)
{
    RecordingI2cBus bus;
    addGauge(bus);
    EXPECT_EQ(power::diagFault(readGauge(bus)), GaugeFault::None);
}

// uses-cert: stamp GOLD EE35-580A-D46E-4503
TEST(Max17048, FullScaleVoltageDoesNotOverflow)
{
    RecordingI2cBus bus;
    addGauge(bus);
    bus.setBytes(platform::kAddrMax17048, power::kRegVcell.value(),
                 {power_test::kVcellFullByte, power_test::kVcellFullByte});
    const auto reading = readGauge(bus);
    ASSERT_TRUE(reading.has_value());
    EXPECT_EQ(reading->level->voltage.value(),
              power_test::kExpectedFullScaleMv);
}

// uses-cert: stamp GOLD B6A8-68AD-5BE4-B8CD
TEST(Max17048, AbsentGaugeIsAnExplicitStateThatFails)
{
    platform_test::FakeI2cBus bus;
    const auto reading = readGauge(bus);
    ASSERT_TRUE(reading.has_value());
    EXPECT_EQ(reading->presence, GaugePresence::Absent);
    EXPECT_FALSE(reading->level.has_value());
    EXPECT_EQ(bus.calls().size(), 1U);
    expectFail(reading, GaugeFault::Absent);
}

// uses-cert: stamp GOLD 4BD8-5180-C142-C879
TEST(Max17048, TimeoutOfTheProbeIsABusError)
{
    platform_test::FakeI2cBus bus;
    bus.addDevice(platform::kAddrMax17048);
    bus.failNext(PlatformError::Timeout);
    const auto reading = readGauge(bus);
    expectError(reading, PlatformError::Timeout);
    expectFail(reading, GaugeFault::BusError);
}

// uses-cert: stamp GOLD 29FA-72BA-B034-DED7
TEST(Max17048, ZeroVersionIsNotBelieved)
{
    platform_test::FakeI2cBus bus;
    bus.addDevice(platform::kAddrMax17048);
    const auto reading = readGauge(bus);
    expectError(reading, PlatformError::WrongDevice);
    expectFail(reading, GaugeFault::NotAGauge);
}

// uses-cert: stamp GOLD F87D-4C9A-18B8-376A
TEST(Max17048, AnotherVersionFamilyIsNotBelieved)
{
    RecordingI2cBus bus;
    addGauge(bus);
    bus.setBytes(platform::kAddrMax17048, power::kRegVersion.value(),
                 {power_test::kVersionHighByte,
                  power_test::kOtherVersionLowByte});
    const auto reading = readGauge(bus);
    expectError(reading, PlatformError::WrongDevice);
    expectFail(reading, GaugeFault::NotAGauge);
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
