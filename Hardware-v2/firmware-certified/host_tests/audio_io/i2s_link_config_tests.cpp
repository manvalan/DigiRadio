// uses-cert: stamp-file GOLD 8AEB-9AC4-90EA-8D66
/// @file
/// Host tests of the I2S link configuration.

#include <gtest/gtest.h>

#include "aio/audio_constants.hpp"
#include "aio/i2s_link_config.hpp"
#include "audio_io_test_constants.hpp"
#include "platform/board_constants.hpp"

namespace {

using aio::I2sGpioNumbers;
using aio::I2sLinkConfig;

/// The board pins, to be altered one at a time by a test.
// uses-cert: stamp GOLD 3225-D2E3-FECF-8923
I2sGpioNumbers boardPins()
{
    return {
        platform::kPinI2sBclk, platform::kPinI2sWs,
        platform::kPinI2sDout, platform::kPinI2sDin};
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
