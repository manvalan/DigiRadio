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
ChargePhase phaseOf(std::uint8_t reg0b)
{
    return power::decodeStatus(reg0b, 0).phase;
}

/// Expects that a refused read of the register gives its error.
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

TEST(ChargerStatus, DecodesTheFourPhases)
{
    EXPECT_EQ(phaseOf(power_test::kStatusNotCharging),
              ChargePhase::NotCharging);
    EXPECT_EQ(phaseOf(power_test::kStatusPreCharge), ChargePhase::PreCharge);
    EXPECT_EQ(phaseOf(power_test::kStatusFastCharge),
              ChargePhase::FastCharge);
    EXPECT_EQ(phaseOf(power_test::kStatusDone), ChargePhase::Done);
}

TEST(ChargerStatus, DecodesPowerGoodOnAndOff)
{
    EXPECT_TRUE(
        power::decodeStatus(power_test::kStatusFastPowerGood, 0).powerGood);
    EXPECT_FALSE(
        power::decodeStatus(power_test::kStatusFastCharge, 0).powerGood);
}

TEST(ChargerStatus, IgnoresTheOtherStatusBits)
{
    const auto status =
        power::decodeStatus(power_test::kStatusOtherBits, 0);
    EXPECT_EQ(status.phase, ChargePhase::NotCharging);
    EXPECT_FALSE(status.powerGood);
}

TEST(ChargerStatus, PassesTheFaultByteThrough)
{
    EXPECT_EQ(power::decodeStatus(0, power_test::kMixedFaultByte).faults,
              power_test::kMixedFaultByte);
}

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
    EXPECT_EQ(status->faults, power_test::kMixedFaultByte);
    EXPECT_TRUE(bus.writes().empty());
}

TEST(Bq25896Status, ReadsTheFaultRegisterEveryTime)
{
    RecordingI2cBus bus;
    bus.setByte(power::kRegFault, power_test::kBatteryFaultByte);
    power::Bq25896 charger{bus};
    ASSERT_TRUE(charger.status().has_value());
    bus.setByte(power::kRegFault, power_test::kWatchdogFaultByte);
    const auto status = charger.status();
    ASSERT_TRUE(status.has_value());
    EXPECT_EQ(status->faults, power_test::kWatchdogFaultByte);
}

TEST(Bq25896Status, UnreadableStatusRegisterGivesTheError)
{
    expectRefusedRead(power::kRegStatus);
}

TEST(Bq25896Status, UnreadableFaultRegisterGivesTheError)
{
    expectRefusedRead(power::kRegFault);
}

TEST(Bq25896Status, AbsentChargerIsNeverADefaultStatus)
{
    platform_test::FakeI2cBus bus;
    power::Bq25896 charger{bus};
    const auto status = charger.status();
    ASSERT_FALSE(status.has_value());
    EXPECT_EQ(status.error(), PlatformError::Nack);
}
