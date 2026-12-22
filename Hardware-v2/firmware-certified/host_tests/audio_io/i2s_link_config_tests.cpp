// uses-cert: stamp-file GOLD 05A7-A864-F9A1-B541
/// @file
/// Host tests of the I2S link configuration.

#include <gtest/gtest.h>

#include "aio/audio_constants.hpp"
#include "aio/i2s_link_config.hpp"
#include "aio/pcm_frame.hpp"
#include "audio_io_test_constants.hpp"
#include "platform/board_constants.hpp"

namespace {

using aio::I2sGpioNumbers;
using aio::I2sConfigError;
using aio::I2sLinkConfig;

/// The board pins, to be altered one at a time by a test.
// uses-cert: stamp GOLD F20C-F348-9C23-0504
I2sGpioNumbers boardPins()
{
    return {
        core::GpioNumber::fixed(platform::kPinI2sBclk),
        core::GpioNumber::fixed(platform::kPinI2sWs),
        core::GpioNumber::fixed(platform::kPinI2sDout),
        core::GpioNumber::fixed(platform::kPinI2sDin)};
}

}  // namespace

// uses-cert: stamp GOLD 5168-4428-17EB-1954
TEST(AudioConstants, DescribeThePhilipsFrame)
{
    EXPECT_EQ(aio::kI2sSampleRate, aio_test::kExpectedRate);
    EXPECT_EQ(aio::kI2sSlotWidth, aio::SlotWidth::Bits32);
    EXPECT_EQ(sizeof(aio::PcmFrame), 2 * sizeof(aio::PcmSample));
    EXPECT_EQ(aio::kI2sIoTimeout, aio_test::kExpectedTimeout);
}

// uses-cert: stamp GOLD B4C0-D194-BD0D-F3AB
TEST(AudioConstants, KeepTheDefaultDmaQueueOfTheDriver)
{
    EXPECT_EQ(aio::kI2sDma.descriptors, aio_test::kIdfDmaDescriptors);
    EXPECT_EQ(aio::kI2sDma.framesPerDescriptor, aio_test::kIdfDmaFrames);
}

// uses-cert: stamp GOLD 105E-6B36-352E-75AA
TEST(I2sLinkConfig, BoardConfigurationUsesTheBoardPins)
{
    const auto config = I2sLinkConfig::forBoard();
    EXPECT_EQ(config.pins(), boardPins());
    EXPECT_EQ(config.sampleRate(), aio_test::kExpectedRate);
}

// uses-cert: stamp GOLD 3812-4C1F-50E0-BA40
TEST(I2sLinkConfig, CreateAcceptsTheBoardValues)
{
    const auto config =
        I2sLinkConfig::make(boardPins(), aio::kI2sSampleRate);
    ASSERT_TRUE(config.has_value());
    EXPECT_EQ(*config, I2sLinkConfig::forBoard());
}

// uses-cert: stamp GOLD 153B-9F67-A7A3-6B4A
TEST(I2sLinkConfig, CreateRefusesAPinUsedTwice)
{
    auto pins = boardPins();
    pins.din = pins.bclk;
    const auto config = I2sLinkConfig::make(pins, aio::kI2sSampleRate);
    ASSERT_FALSE(config.has_value());
    EXPECT_EQ(config.error(), I2sConfigError::DuplicatePin);
}

// uses-cert: stamp GOLD B91F-1280-F150-E73A
TEST(I2sLinkConfig, CreateRefusesAPinOutsideTheAnalogDomain)
{
    auto pins = boardPins();
    pins.dout = core::GpioNumber::fixed(platform::kPinI2cScl);
    const auto config = I2sLinkConfig::make(pins, aio::kI2sSampleRate);
    ASSERT_FALSE(config.has_value());
    EXPECT_EQ(config.error(), I2sConfigError::NotAnalogDomainPin);
}

// uses-cert: stamp GOLD 0A4B-2B61-B488-5027
TEST(I2sLinkConfig, CreateRefusesAnotherSampleRate)
{
    const auto config =
        I2sLinkConfig::make(boardPins(), aio_test::kCdRate);
    ASSERT_FALSE(config.has_value());
    EXPECT_EQ(config.error(), I2sConfigError::BadRate);
}
