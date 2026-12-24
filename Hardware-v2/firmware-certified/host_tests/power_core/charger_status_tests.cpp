// uses-cert: stamp-file GOLD F4E5-15FE-90BC-A13B
/// @file
/// Host tests of the status and fault registers of the BQ25896.

#include <gtest/gtest.h>

#include "fake_i2c_bus.hpp"
#include "power/bq25896.hpp"
#include "power/bq25896_registers.hpp"
#include "power/charger_status.hpp"
#include "power_core_test_constants.hpp"
#include "battery_management_test_constants.hpp"
#include "recording_i2c_bus.hpp"

namespace {

using platform::PlatformError;
using power::ChargePhase;
using power::InputPower;
using power_test::RecordingI2cBus;

/// Phase decoded from a status byte, with no fault.
// uses-cert: stamp GOLD 2E3B-A212-D96B-2F3D
ChargePhase phaseOf(std::uint8_t reg0b)
{
    return power::decodeStatus(power::ChargerByte{reg0b}, {}).phase;
}

/// Input state decoded from a status byte.
// uses-cert: stamp GOLD 2A67-9FD8-554D-067A
InputPower inputOf(std::uint8_t reg0b)
{
    return power::decodeStatus(power::ChargerByte{reg0b}, {}).input;
}

/// The faults of the byte.
// uses-cert: stamp GOLD 795A-BC0D-2F2F-EC3E
power::FaultSet faultsOf(std::uint8_t byte)
{
    return power::FaultSet{power::ChargerByte{byte}};
}

/// Expects that a refused read of the register gives its error.
// uses-cert: stamp GOLD 48D2-81A7-18F9-0626
void expectRefusedRead(power::ChargerRegister reg)
{
    RecordingI2cBus bus;
    bus.inject({.refusedRead = reg});
    power::Bq25896 charger{bus};
    const auto status = charger.status();
    ASSERT_FALSE(status.has_value());
    EXPECT_EQ(status.error(), PlatformError::Nack);
}

/// The byte of one answer of REG0C.
// uses-cert: stamp GOLD B8E4-6960-8B63-36CD
std::uint8_t byteOf(power::FaultSet faults)
{
    return faults.raw().value();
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

// uses-cert: stamp GOLD C217-5DD5-E64E-EB31
TEST(ChargerStatus, DecodesPowerGoodOnAndOff)
{
    EXPECT_EQ(inputOf(power_test::kStatusFastPowerGood), InputPower::Good);
    EXPECT_EQ(inputOf(power_test::kStatusFastCharge), InputPower::NotGood);
}

// uses-cert: stamp GOLD BB7B-F15A-B500-7A39
TEST(ChargerStatus, IgnoresTheOtherStatusBits)
{
    const auto status =
        power::decodeStatus(
        power::ChargerByte{power_test::kStatusOtherBits}, {});
    EXPECT_EQ(status.phase, ChargePhase::NotCharging);
    EXPECT_EQ(status.input, InputPower::NotGood);
}

// uses-cert: stamp GOLD 6C7E-6CC7-7306-F550
TEST(ChargerStatus, PassesBothFaultBytesThrough)
{
    const auto status = power::decodeStatus(
        power::ChargerByte{0},
        {faultsOf(power_test::kBatteryFaultByte),
         faultsOf(power_test::kMixedFaultByte)});
    EXPECT_EQ(byteOf(status.faults.latched), power_test::kBatteryFaultByte);
    EXPECT_EQ(byteOf(status.faults.present), power_test::kMixedFaultByte);
}

// uses-cert: stamp GOLD 568A-0A54-CAC6-92EE
TEST(Bq25896Status, ReadsStatusAndFaultRegisters)
{
    RecordingI2cBus bus;
    bus.setByte(power::kRegStatus, power_test::kStatusFastPowerGood);
    bus.setByte(power::kRegFault, power_test::kMixedFaultByte);
    power::Bq25896 charger{bus};
    const auto status = charger.status();
    ASSERT_TRUE(status.has_value());
    EXPECT_EQ(status->phase, ChargePhase::FastCharge);
    EXPECT_EQ(status->input, InputPower::Good);
    EXPECT_EQ(byteOf(status->faults.present), power_test::kMixedFaultByte);
    EXPECT_TRUE(bus.writes().empty());
}

// uses-cert: stamp GOLD 436C-7FF7-FD0F-564A
TEST(Bq25896Status, ReadsTheFaultRegisterEveryTime)
{
    RecordingI2cBus bus;
    bus.setByte(power::kRegFault, power_test::kBatteryFaultByte);
    power::Bq25896 charger{bus};
    ASSERT_TRUE(charger.status().has_value());
    bus.setByte(power::kRegFault, power_test::kWatchdogFaultByte);
    const auto status = charger.status();
    ASSERT_TRUE(status.has_value());
    EXPECT_EQ(byteOf(status->faults.present), power_test::kWatchdogFaultByte);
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

// uses-cert: stamp GOLD 8305-C4C3-6F65-13E2
TEST(Bq25896Status, ReadsTheLatchedThenTheCurrentFaults)
{
    RecordingI2cBus bus;
    bus.inject({.latchedFault = power_test::kBatteryFaultByte});
    power::Bq25896 charger{bus};
    const auto status = charger.status();
    ASSERT_TRUE(status.has_value());
    EXPECT_EQ(byteOf(status->faults.latched), power_test::kBatteryFaultByte);
    EXPECT_EQ(byteOf(status->faults.present), 0);
    EXPECT_EQ(bus.reads(),
              (std::vector<power::ChargerRegister>{
                  power::kRegPartInfo, power::kRegStatus, power::kRegFault,
                  power::kRegFault}));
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

// uses-cert: stamp GOLD 41E3-F16F-25E1-9C98
TEST(Bq25896Status, NamesEverySourceOfVbusStat)
{
    using power::ChargerByte;
    using power::InputSource;
    EXPECT_EQ(power::inputSourceOf(ChargerByte{power_test::kNoInputStatusByte}),
              InputSource::None);
    EXPECT_EQ(power::inputSourceOf(ChargerByte{power_test::kUsbHostStatusByte}),
              InputSource::UsbHost);
    EXPECT_EQ(power::inputSourceOf(ChargerByte{power_test::kAdapterStatusByte}),
              InputSource::Adapter);
    EXPECT_EQ(power::inputSourceOf(ChargerByte{power_test::kOtgStatusByte}),
              InputSource::Otg);
    EXPECT_EQ(power::inputSourceOf(
                  ChargerByte{power_test::kUnnamedSourceStatusByte}),
              InputSource::Other);
}

// uses-cert: stamp GOLD 9E9C-4D11-E7EF-79A0
TEST(Bq25896Status, TheStatusCarriesTheSource)
{
    RecordingI2cBus bus;
    bus.setByte(power::kRegStatus, power_test::kAdapterStatusByte);
    power::Bq25896 charger{bus};
    const auto status = charger.status();
    ASSERT_TRUE(status.has_value());
    EXPECT_EQ(status->source, power::InputSource::Adapter);
}

// uses-cert: stamp GOLD 9E0D-A906-9BFA-B576
TEST(Bq25896Status, DecodesTheThermalAndInputLimits)
{
    using power::ChargerByte;
    const auto hot = power::regulationOf(
        ChargerByte{power_test::kThermalRegulationByte},
        ChargerByte{power_test::kBothDpmByte});
    EXPECT_EQ(hot.die, power::DieRegulation::Regulating);
    EXPECT_EQ(hot.input, power::InputLimit::Both);
    const auto calm = power::regulationOf(
        ChargerByte{power_test::kNoThermalRegulationByte},
        ChargerByte{power_test::kNoDpmByte});
    EXPECT_EQ(calm.die, power::DieRegulation::Normal);
    EXPECT_EQ(calm.input, power::InputLimit::None);
    EXPECT_EQ(power::regulationOf(ChargerByte{0},
                                  ChargerByte{power_test::kVoltageDpmByte})
                  .input,
              power::InputLimit::Voltage);
    EXPECT_EQ(power::regulationOf(ChargerByte{0},
                                  ChargerByte{power_test::kCurrentDpmByte})
                  .input,
              power::InputLimit::Current);
}

// uses-cert: stamp GOLD 48D8-9AAE-2E50-1494
TEST(Bq25896Status, TheAdcReadsTheRegulation)
{
    RecordingI2cBus bus;
    bus.setByte(power::kRegBatteryAdc, power_test::kThermalRegulationByte);
    bus.setByte(power::kRegDpmStatus, power_test::kCurrentDpmByte);
    power::Bq25896 charger{bus};
    const auto read = charger.adc().regulation();
    ASSERT_TRUE(read.has_value());
    EXPECT_EQ(read->die, power::DieRegulation::Regulating);
    EXPECT_EQ(read->input, power::InputLimit::Current);
}
