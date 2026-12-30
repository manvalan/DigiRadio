// uses-cert: stamp-file GOLD C556-9204-8BA7-E1F5
/// @file
/// Host tests of the power of the optical transmitter on the ADAU bus: only
/// TX_PWR changes, the other bits of POWER_ENABLE1 are written back.

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <vector>

#include "dsp/datasheet_register_constants.hpp"
#include "dsp/toslink_pin_register.hpp"
#include "fakes.hpp"
#include "toslink_test_constants.hpp"

namespace {

using namespace dsp::test;
using dsp::DspError;
using dsp::mixer::OutputPower;

/// Bytes of one 16 bit register on the wire.
using Word = std::array<std::uint8_t, 2>;

// uses-cert: stamp GOLD D936-EACE-8B4D-0B97
class ToslinkPin : public ::testing::Test {
protected:
    dsp::fakes::CallLog log_;
    dsp::fakes::FakeAdauBus bus_{log_};
    dsp::AdauRegisters registers_{bus_};
    dsp::mixer::ToslinkPinRegister pin_{registers_};

    /// Puts those bytes in the register of the chip.
    // uses-cert: stamp GOLD 237D-D310-EF23-BA36
    void hold(Word bytes)
    {
        bus_.preload(kTxPowerAddress, {bytes.begin(), bytes.end()});
    }

    /// What the register reads as with those bytes on the chip.
    // uses-cert: stamp GOLD CE53-6D79-8EC7-AB97
    std::expected<OutputPower, DspError> readOf(Word bytes)
    {
        hold(bytes);
        return pin_.read();
    }

    /// Whether writing the power over those bytes leaves the wanted ones.
    // uses-cert: stamp GOLD F963-DDB4-3A19-9714
    bool writes(Word before, OutputPower power, Word after)
    {
        hold(before);
        const std::size_t written = bus_.writes().size();
        return pin_.write(power) && bus_.writes().size() == written + 1
            && bus_.writes().back().address == kTxPowerAddress
            && std::ranges::equal(bus_.writes().back().data, after);
    }
};

/// The register and the bit written by hand are those of the data sheet.
// uses-cert: stamp GOLD CB12-4864-EF9E-D54F
TEST(DatasheetRegisters, TheTransmitterPowerIsThatOfTheDataSheet)
{
    EXPECT_EQ(dsp::kRegSpdifTxPower, kTxPowerAddress);
    EXPECT_EQ(dsp::kSpdifTxPowerBit, kTxPowerBit);
}

// uses-cert: stamp GOLD 18C0-08EB-BDE5-1B23
TEST_F(ToslinkPin, OnAndOffChangeOnlyTxPwr)
{
    EXPECT_TRUE(writes(kPowerOthersBytes, OutputPower::On, kPowerAllBytes));
    EXPECT_TRUE(writes(kPowerAllBytes, OutputPower::Off, kPowerOthersBytes));
    EXPECT_TRUE(writes(kTxDisabledBytes, OutputPower::On, kPowerTxOnlyBytes));
    EXPECT_TRUE(writes(kPowerTxOnlyBytes, OutputPower::Off,
                       kTxDisabledBytes));
}

// uses-cert: stamp GOLD 3B25-F4F9-7DD9-16D5
TEST_F(ToslinkPin, ItReadsOnlyItsBit)
{
    EXPECT_EQ(readOf(kPowerTxOnlyBytes), OutputPower::On);
    EXPECT_EQ(readOf(kPowerAllBytes), OutputPower::On);
    EXPECT_EQ(readOf(kPowerOthersBytes), OutputPower::Off);
    EXPECT_EQ(readOf(kTxDisabledBytes), OutputPower::Off);
}

// uses-cert: stamp GOLD BD32-4F26-A82F-50CE
TEST_F(ToslinkPin, AWordTheRegisterCannotHoldIsUnhealthyAndNotWritten)
{
    EXPECT_EQ(readOf(kPowerReservedBytes).error(), DspError::Unhealthy);
    EXPECT_EQ(readOf(kTxSilentBytes).error(), DspError::Unhealthy);
    EXPECT_EQ(pin_.write(OutputPower::Off).error(), DspError::Unhealthy);
    EXPECT_TRUE(bus_.writes().empty());
}

// uses-cert: stamp GOLD 3792-C80E-D652-6E37
TEST_F(ToslinkPin, ABusErrorIsPassedOnAndNothingIsWritten)
{
    bus_.failOnCall(1);
    EXPECT_EQ(pin_.write(OutputPower::On).error(), DspError::Spi);
    EXPECT_TRUE(bus_.writes().empty());
    bus_.failOnCall(2);
    EXPECT_EQ(pin_.read().error(), DspError::Spi);
}

}  // namespace
