// uses-cert: stamp-file GOLD 2D06-469D-F9E7-4079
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
// uses-cert: stamp GOLD 0E0E-5506-3BA7-586C
I2sGpioNumbers boardPins()
{
    return {
        platform::kPinI2sBclk,
        platform::kPinI2sWs,
        platform::kPinI2sDout,
        platform::kPinI2sDin};
}

}  // namespace

// uses-cert: stamp GOLD CCE3-71E3-F4EB-2242
TEST(AudioConstants, DescribeThePhilipsFrame)
{
    EXPECT_EQ(aio::kI2sSampleRate, aio_test::kExpectedRate);
    EXPECT_EQ(aio::kI2sSlotWidth, aio::SlotWidth::Bits32);
    EXPECT_EQ(sizeof(aio::PcmFrame), 2 * sizeof(aio::PcmSample));
    EXPECT_EQ(aio::kI2sIoTimeout, aio_test::kExpectedTimeout);
}

// uses-cert: stamp GOLD D097-A61C-BF02-5439
TEST(AudioConstants, KeepTheDefaultDmaQueueOfTheDriver)
{
    EXPECT_EQ(aio::kI2sDma.descriptors, aio_test::kIdfDmaDescriptors);
    EXPECT_EQ(aio::kI2sDma.framesPerDescriptor, aio_test::kIdfDmaFrames);
}

// uses-cert: stamp GOLD E773-B1FF-4690-1F55
TEST(I2sLinkConfig, BoardConfigurationUsesTheBoardPins)
{
    const auto config = I2sLinkConfig::forBoard();
    EXPECT_EQ(config.pins(), boardPins());
    EXPECT_EQ(config.sampleRate(), aio_test::kExpectedRate);
}

// uses-cert: stamp GOLD E1CF-5D16-CD61-6EA0
TEST(I2sLinkConfig, CreateAcceptsTheBoardValues)
{
    const auto config =
        I2sLinkConfig::make(boardPins(), aio::kI2sSampleRate);
    ASSERT_TRUE(config.has_value());
    EXPECT_EQ(*config, I2sLinkConfig::forBoard());
}

// uses-cert: stamp GOLD 6DE8-873B-AD02-6F92
TEST(I2sLinkConfig, CreateRefusesAPinUsedTwice)
{
    auto pins = boardPins();
    pins.din = pins.bclk;
    const auto config = I2sLinkConfig::make(pins, aio::kI2sSampleRate);
    ASSERT_FALSE(config.has_value());
    EXPECT_EQ(config.error(), I2sConfigError::DuplicatePin);
}

// uses-cert: stamp GOLD 9511-F132-C17B-825C
TEST(I2sLinkConfig, CreateRefusesAPinOutsideTheAnalogDomain)
{
    auto pins = boardPins();
    pins.dout = platform::kPinI2cScl;
    const auto config = I2sLinkConfig::make(pins, aio::kI2sSampleRate);
    ASSERT_FALSE(config.has_value());
    EXPECT_EQ(config.error(), I2sConfigError::NotAnalogDomainPin);
}

// uses-cert: stamp GOLD F630-C1BB-5E30-D870
TEST(I2sLinkConfig, CreateRefusesAnotherSampleRate)
{
    const auto config =
        I2sLinkConfig::make(boardPins(), aio_test::kCdRate);
    ASSERT_FALSE(config.has_value());
    EXPECT_EQ(config.error(), I2sConfigError::BadRate);
}
