// uses-cert: stamp-file GOLD FB04-19C3-61AE-D187
/// @file
/// Host tests of the I2S link configuration.

#include <gtest/gtest.h>

#include "aio/audio_constants.hpp"
#include "aio/i2s_link_config.hpp"
#include "audio_io_test_constants.hpp"
#include "platform/board_constants.hpp"

namespace {

using aio::I2sGpioNumbers;
using aio::I2sConfigError;
using aio::I2sLinkConfig;

/// The board pins, to be altered one at a time by a test.
// uses-cert: stamp GOLD 1CD0-F33D-66E3-09FF
I2sGpioNumbers boardPins()
{
    return {
        platform::kPinI2sBclk.value(), platform::kPinI2sWs.value(),
        platform::kPinI2sDout.value(), platform::kPinI2sDin.value()};
}

}  // namespace

// uses-cert: stamp GOLD 09F3-3D94-A20F-E909
TEST(AudioConstants, DescribeThePhilipsFrame)
{
    EXPECT_EQ(aio::kI2sSampleRateHz, aio_test::kExpectedRateHz);
    EXPECT_EQ(aio::kI2sSlotBits, aio_test::kExpectedSlotBits);
    EXPECT_EQ(aio::kI2sSlotCount, 2);
    EXPECT_EQ(aio::kI2sIoTimeoutMs, aio_test::kExpectedTimeoutMs);
}

// uses-cert: stamp GOLD 0988-FA49-0191-6D07
TEST(I2sLinkConfig, BoardConfigurationUsesTheBoardPins)
{
    const auto config = I2sLinkConfig::forBoard();
    EXPECT_EQ(config.pins(), boardPins());
    EXPECT_EQ(config.rateHz(), aio_test::kExpectedRateHz);
}

// uses-cert: stamp GOLD 85FD-7F87-6A32-E408
TEST(I2sLinkConfig, CreateAcceptsTheBoardValues)
{
    const auto config =
        I2sLinkConfig::create(boardPins(), aio::kI2sSampleRateHz);
    ASSERT_TRUE(config.has_value());
    EXPECT_EQ(*config, I2sLinkConfig::forBoard());
}

// uses-cert: stamp GOLD CB9B-7F59-5414-F90A
TEST(I2sLinkConfig, CreateRefusesAPinUsedTwice)
{
    auto pins = boardPins();
    pins.din = pins.bclk;
    const auto config = I2sLinkConfig::create(pins, aio::kI2sSampleRateHz);
    ASSERT_FALSE(config.has_value());
    EXPECT_EQ(config.error(), I2sConfigError::DuplicatePin);
}

// uses-cert: stamp GOLD 8E3C-2F5B-16B1-6760
TEST(I2sLinkConfig, CreateRefusesAPinOutsideTheAnalogDomain)
{
    auto pins = boardPins();
    pins.dout = platform::kPinI2cScl.value();
    const auto config = I2sLinkConfig::create(pins, aio::kI2sSampleRateHz);
    ASSERT_FALSE(config.has_value());
    EXPECT_EQ(config.error(), I2sConfigError::NotAnalogDomainPin);
}

// uses-cert: stamp GOLD B8DE-3EB9-2EB6-8420
TEST(I2sLinkConfig, CreateRefusesAnotherSampleRate)
{
    const auto config =
        I2sLinkConfig::create(boardPins(), aio_test::kCdRateHz);
    ASSERT_FALSE(config.has_value());
    EXPECT_EQ(config.error(), I2sConfigError::BadRate);
}
