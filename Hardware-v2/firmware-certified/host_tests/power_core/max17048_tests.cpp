// uses-cert: stamp-file GOLD D217-322C-F942-80A5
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
// uses-cert: stamp GOLD C84E-011B-8655-853F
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
// uses-cert: stamp GOLD A329-61ED-EE9B-F491
platform::PlatformResult<power::GaugeReading> readGauge(
    platform::II2cBus& bus)
{
    power::Max17048 gauge{bus};
    return gauge.read();
}

/// Expects a failed verdict for the reason.
// uses-cert: stamp GOLD A547-8FB4-5E94-F1C0
void expectFail(
    const platform::PlatformResult<power::GaugeReading>& reading,
    GaugeFault expected)
{
    EXPECT_EQ(power::diagFault(reading), expected);
}

/// Expects the read to have failed with the error.
// uses-cert: stamp GOLD FFF5-054E-48E2-5CDA
void expectError(
    const platform::PlatformResult<power::GaugeReading>& reading,
    PlatformError error)
{
    ASSERT_FALSE(reading.has_value());
    EXPECT_EQ(reading.error(), error);
}

/// Expects a refused read of one gauge register to be a bus error.
// uses-cert: stamp GOLD 6EC7-27FE-2407-3018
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
// uses-cert: stamp GOLD 08C1-931D-1D64-9DF1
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
// uses-cert: stamp GOLD 7A0C-7C5C-87B5-13E0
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

// uses-cert: stamp GOLD 44A0-BE6D-67C0-4FE4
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

// uses-cert: stamp GOLD B753-4D70-17B6-78CC
TEST(Max17048, PresentGaugePassesTheDiagnostic)
{
    RecordingI2cBus bus;
    addGauge(bus);
    EXPECT_EQ(power::diagFault(readGauge(bus)), GaugeFault::None);
}

// uses-cert: stamp GOLD 490C-5AB9-7689-A0DB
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

// uses-cert: stamp GOLD C6FC-6331-39B2-8E47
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

// uses-cert: stamp GOLD 99A6-A58C-D58D-B4BE
TEST(Max17048, TimeoutOfTheProbeIsABusError)
{
    platform_test::FakeI2cBus bus;
    bus.addDevice(platform::kAddrMax17048);
    bus.failNext(PlatformError::Timeout);
    const auto reading = readGauge(bus);
    expectError(reading, PlatformError::Timeout);
    expectFail(reading, GaugeFault::BusError);
}

// uses-cert: stamp GOLD C7F4-43ED-D4D3-1E6F
TEST(Max17048, ZeroVersionIsNotBelieved)
{
    platform_test::FakeI2cBus bus;
    bus.addDevice(platform::kAddrMax17048);
    const auto reading = readGauge(bus);
    expectError(reading, PlatformError::WrongDevice);
    expectFail(reading, GaugeFault::NotAGauge);
}

// uses-cert: stamp GOLD 9BE1-6A96-6637-468D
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

// uses-cert: stamp GOLD 5A3B-0ACA-67E3-83FF
TEST(Max17048, ShortVersionIsNotBelieved)
{
    expectShortRegister(power::kRegVersion);
}

// uses-cert: stamp GOLD 03C8-C671-B484-738D
TEST(Max17048, ShortVoltageIsNotBelieved)
{
    expectShortRegister(power::kRegVcell);
}

// uses-cert: stamp GOLD C2AC-41EA-71D0-C92D
TEST(Max17048, ShortChargeIsNotBelieved)
{
    expectShortRegister(power::kRegSoc);
}

// uses-cert: stamp GOLD 3742-A1C1-1FF3-F499
TEST(Max17048, RefusedVersionReadIsABusError)
{
    expectRefusedRegister(power::kRegVersion);
}

// uses-cert: stamp GOLD 9381-F0D5-39AF-E6F8
TEST(Max17048, RefusedVoltageReadIsABusError)
{
    expectRefusedRegister(power::kRegVcell);
}

// uses-cert: stamp GOLD F9A6-C578-DB1F-3743
TEST(Max17048, RefusedChargeReadIsABusError)
{
    expectRefusedRegister(power::kRegSoc);
}

// uses-cert: stamp GOLD 8189-4A5A-C6ED-CC2B
TEST(Max17048, DriverErrorOfTheVoltageReadIsABusError)
{
    expectBusErrorOnVoltage(PlatformError::Driver);
}

// uses-cert: stamp GOLD DF1C-CEC3-C8D3-B9B1
TEST(Max17048, TimeoutOfTheVoltageReadIsABusError)
{
    expectBusErrorOnVoltage(PlatformError::Timeout);
}
