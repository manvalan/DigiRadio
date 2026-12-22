// uses-cert: stamp-file GOLD 3C42-5208-F409-FD31
/// @file
/// Host tests of the status and fault registers of the BQ25896.

#include <gtest/gtest.h>

#include "fake_i2c_bus.hpp"
#include "power/bq25896.hpp"
#include "power/bq25896_registers.hpp"
#include "power/charger_status.hpp"
#include "power_core_test_constants.hpp"
#include "recording_i2c_bus.hpp"

namespace {

using platform::PlatformError;
using power::ChargePhase;
using power_test::RecordingI2cBus;

/// Phase decoded from a status byte, with no fault.
// uses-cert: stamp GOLD D2D8-32BA-0154-3332
ChargePhase phaseOf(std::uint8_t reg0b)
{
    return power::decodeStatus(reg0b, {}).phase;
}

/// Expects that a refused read of the register gives its error.
// uses-cert: stamp GOLD 662E-E456-B760-FEED
void expectRefusedRead(std::uint8_t reg)
{
    RecordingI2cBus bus;
    bus.inject({.refusedRead = reg});
    power::Bq25896 charger{bus};
    const auto status = charger.status();
    ASSERT_FALSE(status.has_value());
    EXPECT_EQ(status.error(), PlatformError::Nack);
}

}  // namespace

// uses-cert: stamp GOLD 5242-1981-1515-B6EE
TEST(ChargerStatus, DecodesTheFourPhases)
{
    EXPECT_EQ(phaseOf(power_test::kStatusNotCharging),
              ChargePhase::NotCharging);
    EXPECT_EQ(phaseOf(power_test::kStatusPreCharge), ChargePhase::PreCharge);
    EXPECT_EQ(phaseOf(power_test::kStatusFastCharge),
              ChargePhase::FastCharge);
    EXPECT_EQ(phaseOf(power_test::kStatusDone), ChargePhase::Done);
}

// uses-cert: stamp GOLD AC85-D269-5EDE-ACB1
TEST(ChargerStatus, DecodesPowerGoodOnAndOff)
{
    EXPECT_TRUE(
        power::decodeStatus(power_test::kStatusFastPowerGood, {}).powerGood);
    EXPECT_FALSE(
        power::decodeStatus(power_test::kStatusFastCharge, {}).powerGood);
}

// uses-cert: stamp GOLD B9A6-EBDC-AFC8-1002
TEST(ChargerStatus, IgnoresTheOtherStatusBits)
{
    const auto status =
        power::decodeStatus(power_test::kStatusOtherBits, {});
    EXPECT_EQ(status.phase, ChargePhase::NotCharging);
    EXPECT_FALSE(status.powerGood);
}

// uses-cert: stamp GOLD E441-5817-02E2-F45D
TEST(ChargerStatus, PassesBothFaultBytesThrough)
{
    const auto status = power::decodeStatus(
        0, {power_test::kBatteryFaultByte, power_test::kMixedFaultByte});
    EXPECT_EQ(status.faults.latched, power_test::kBatteryFaultByte);
    EXPECT_EQ(status.faults.current, power_test::kMixedFaultByte);
}

// uses-cert: stamp GOLD 8E39-5F12-6048-2C1A
TEST(Bq25896Status, ReadsStatusAndFaultRegisters)
{
    RecordingI2cBus bus;
    bus.setByte(power::kRegStatus, power_test::kStatusFastPowerGood);
    bus.setByte(power::kRegFault, power_test::kMixedFaultByte);
    power::Bq25896 charger{bus};
    const auto status = charger.status();
    ASSERT_TRUE(status.has_value());
    EXPECT_EQ(status->phase, ChargePhase::FastCharge);
    EXPECT_TRUE(status->powerGood);
    EXPECT_EQ(status->faults.current, power_test::kMixedFaultByte);
    EXPECT_TRUE(bus.writes().empty());
}

// uses-cert: stamp GOLD D424-65E8-B2B2-0038
TEST(Bq25896Status, ReadsTheFaultRegisterEveryTime)
{
    RecordingI2cBus bus;
    bus.setByte(power::kRegFault, power_test::kBatteryFaultByte);
    power::Bq25896 charger{bus};
    ASSERT_TRUE(charger.status().has_value());
    bus.setByte(power::kRegFault, power_test::kWatchdogFaultByte);
    const auto status = charger.status();
    ASSERT_TRUE(status.has_value());
    EXPECT_EQ(status->faults.current, power_test::kWatchdogFaultByte);
}

// uses-cert: stamp GOLD 8556-1D32-09A5-73F2
TEST(Bq25896Status, UnreadableStatusRegisterGivesTheError)
{
    expectRefusedRead(power::kRegStatus);
}

// uses-cert: stamp GOLD ADE9-6BFA-AAEA-8DF5
TEST(Bq25896Status, UnreadableFaultRegisterGivesTheError)
{
    expectRefusedRead(power::kRegFault);
}

// uses-cert: stamp GOLD 4D5B-EE5F-570A-B892
TEST(Bq25896Status, AbsentChargerIsNeverADefaultStatus)
{
    platform_test::FakeI2cBus bus;
    power::Bq25896 charger{bus};
    const auto status = charger.status();
    ASSERT_FALSE(status.has_value());
    EXPECT_EQ(status.error(), PlatformError::Nack);
}

// uses-cert: stamp GOLD 3E6F-9AAA-AE4A-074E
TEST(Bq25896Status, ReadsTheLatchedThenTheCurrentFaults)
{
    RecordingI2cBus bus;
    bus.inject({.latchedFault = power_test::kBatteryFaultByte});
    power::Bq25896 charger{bus};
    const auto status = charger.status();
    ASSERT_TRUE(status.has_value());
    EXPECT_EQ(status->faults.latched, power_test::kBatteryFaultByte);
    EXPECT_EQ(status->faults.current, 0);
    EXPECT_EQ(bus.reads(),
              (std::vector<std::uint8_t>{
                  power::kRegStatus, power::kRegFault, power::kRegFault}));
}

/// REG0B bit 1 always reads 1 (p.44): a byte without it is not a BQ25896.
// uses-cert: stamp GOLD 7FDA-1056-5523-43DB
TEST(Bq25896Status, AStatusByteWithoutItsFixedBitIsNeverAStatus)
{
    RecordingI2cBus bus;
    bus.setByte(power::kRegStatus, power_test::kStatusStuckLowByte);
    power::Bq25896 charger{bus};
    const auto status = charger.status();
    ASSERT_FALSE(status.has_value());
    EXPECT_EQ(status.error(), PlatformError::Driver);
}
