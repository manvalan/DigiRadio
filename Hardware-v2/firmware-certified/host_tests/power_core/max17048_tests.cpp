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
platform::PlatformResult<power::GaugeReading> readGauge(
    platform::II2cBus& bus)
{
    power::Max17048 gauge{bus};
    return gauge.read();
}

/// Expects a failed verdict for the reason.
void expectFail(
    const platform::PlatformResult<power::GaugeReading>& reading,
    GaugeReason reason)
{
    const power::GaugeVerdict verdict = power::diagVerdict(reading);
    EXPECT_EQ(verdict.verdict, Verdict::Fail);
    EXPECT_EQ(verdict.reason, reason);
}

/// Expects the read to have failed with the error.
void expectError(
    const platform::PlatformResult<power::GaugeReading>& reading,
    PlatformError error)
{
    ASSERT_FALSE(reading.has_value());
    EXPECT_EQ(reading.error(), error);
}

/// Expects a refused read of one gauge register to be a bus error.
void expectRefusedRegister(std::uint8_t reg)
{
    RecordingI2cBus bus;
    addGauge(bus);
    bus.inject({.refusedRead = reg});
    const auto reading = readGauge(bus);
    expectError(reading, PlatformError::Nack);
    expectFail(reading, GaugeReason::BusError);
}

/// Expects a one-byte answer of the register not to be believed.
void expectShortRegister(std::uint8_t reg)
{
    RecordingI2cBus bus;
    addGauge(bus);
    bus.setBytes(platform::kAddrMax17048, reg,
                 {power_test::kVersionHighByte});
    const auto reading = readGauge(bus);
    expectError(reading, PlatformError::Driver);
    expectFail(reading, GaugeReason::NotAGauge);
}

}  // namespace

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

TEST(Max17048, PresentGaugePassesTheDiagnostic)
{
    RecordingI2cBus bus;
    addGauge(bus);
    const power::GaugeVerdict verdict = power::diagVerdict(readGauge(bus));
    EXPECT_EQ(verdict.verdict, Verdict::Pass);
    EXPECT_EQ(verdict.reason, GaugeReason::None);
}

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

TEST(Max17048, TimeoutOfTheProbeIsABusError)
{
    platform_test::FakeI2cBus bus;
    bus.addDevice(platform::kAddrMax17048);
    bus.failNext(PlatformError::Timeout);
    const auto reading = readGauge(bus);
    expectError(reading, PlatformError::Timeout);
    expectFail(reading, GaugeReason::BusError);
}

TEST(Max17048, ZeroVersionIsNotBelieved)
{
    platform_test::FakeI2cBus bus;
    bus.addDevice(platform::kAddrMax17048);
    const auto reading = readGauge(bus);
    expectError(reading, PlatformError::Driver);
    expectFail(reading, GaugeReason::NotAGauge);
}

TEST(Max17048, AnotherVersionFamilyIsNotBelieved)
{
    RecordingI2cBus bus;
    addGauge(bus);
    bus.setBytes(platform::kAddrMax17048, power::kRegVersion,
                 {power_test::kVersionHighByte,
                  power_test::kOtherVersionLowByte});
    const auto reading = readGauge(bus);
    expectError(reading, PlatformError::Driver);
    expectFail(reading, GaugeReason::NotAGauge);
}

TEST(Max17048, ShortVersionIsNotBelieved)
{
    expectShortRegister(power::kRegVersion);
}

TEST(Max17048, ShortVoltageIsNotBelieved)
{
    expectShortRegister(power::kRegVcell);
}

TEST(Max17048, ShortChargeIsNotBelieved)
{
    expectShortRegister(power::kRegSoc);
}

TEST(Max17048, RefusedVersionReadIsABusError)
{
    expectRefusedRegister(power::kRegVersion);
}

TEST(Max17048, RefusedVoltageReadIsABusError)
{
    expectRefusedRegister(power::kRegVcell);
}

TEST(Max17048, RefusedChargeReadIsABusError)
{
    expectRefusedRegister(power::kRegSoc);
}
