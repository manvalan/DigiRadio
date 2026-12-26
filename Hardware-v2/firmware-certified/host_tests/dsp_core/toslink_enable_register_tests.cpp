// uses-cert: stamp-file GOLD FCB4-FE12-8E54-4B5B
/// @file
/// Host tests of the transmitter enable register on the ADAU bus.

#include <gtest/gtest.h>

#include "dsp/datasheet_register_constants.hpp"
#include "dsp/toslink_enable_register.hpp"
#include "fakes.hpp"
#include "toslink_test_constants.hpp"

namespace {

using namespace dsp::test;
using dsp::DspError;
using dsp::mixer::OutputPower;

// uses-cert: stamp GOLD CADA-8C6A-DC45-112B
class ToslinkRegister : public ::testing::Test {
protected:
    dsp::fakes::CallLog log_;
    dsp::fakes::FakeAdauBus bus_{log_};
    dsp::AdauRegisters registers_{bus_};
    dsp::mixer::ToslinkEnableRegister enable_{registers_};

    /// What the register reads as with those bytes on the chip.
    // uses-cert: stamp GOLD 6B3F-A4CE-2CF5-707E
    std::expected<OutputPower, DspError> readOf(
        std::array<std::uint8_t, 2> bytes)
    {
        bus_.serve(kTxEnableAddress, {bytes.begin(), bytes.end()});
        return enable_.read();
    }
};

/// The one register address written by hand is that of the data sheet.
// uses-cert: stamp GOLD 17FF-1FE4-2D96-8FEB
TEST(DatasheetRegisters, TheTransmitterEnableIsThatOfTheDataSheet)
{
    EXPECT_EQ(dsp::kRegSpdifTxEn, kTxEnableAddress);
    EXPECT_EQ(dsp::kSpdifTxEnabled, 1);
    EXPECT_EQ(dsp::kSpdifTxDisabled, 0);
}

// uses-cert: stamp GOLD AE7E-502D-056F-7C31
TEST_F(ToslinkRegister, OnIsOneAtTheTransmitterEnable)
{
    ASSERT_TRUE(enable_.write(OutputPower::On));
    ASSERT_TRUE(enable_.write(OutputPower::Off));
    ASSERT_EQ(bus_.writes().size(), 2);
    EXPECT_EQ(bus_.writes().front().address, kTxEnableAddress);
    EXPECT_TRUE(std::ranges::equal(
        bus_.writes().front().data, kTxEnabledBytes));
    EXPECT_TRUE(std::ranges::equal(
        bus_.writes().back().data, kTxDisabledBytes));
}

// uses-cert: stamp GOLD A5A5-A128-3C13-6CCF
TEST_F(ToslinkRegister, ItReadsOnAndOff)
{
    EXPECT_EQ(readOf(kTxEnabledBytes), OutputPower::On);
    EXPECT_EQ(readOf(kTxDisabledBytes), OutputPower::Off);
}

// uses-cert: stamp GOLD 4315-CE27-95E3-F7CB
TEST_F(ToslinkRegister, AWordTheRegisterCannotHoldIsUnhealthy)
{
    EXPECT_EQ(readOf(kTxReservedBytes).error(), DspError::Unhealthy);
    EXPECT_EQ(readOf(kTxSilentBytes).error(), DspError::Unhealthy);
}

// uses-cert: stamp GOLD 0657-C2BA-EA82-403F
TEST_F(ToslinkRegister, ABusErrorIsPassedOn)
{
    bus_.failOnCall(1);
    EXPECT_EQ(enable_.read().error(), DspError::Spi);
}

}  // namespace
