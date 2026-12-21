// uses-cert: stamp-file GOLD D68B-A3D0-45EC-3731
/// @file
/// Host tests of the SPI device interface, run through its fake.

#include <cstdint>
#include <vector>

#include <gtest/gtest.h>

#include "bus_test_constants.hpp"
#include "fake_spi_device.hpp"
#include "platform/platform_error.hpp"

namespace {

using platform::PlatformError;
using platform_test::FakeSpiDevice;

}  // namespace

// uses-cert: stamp GOLD 648E-B73D-539B-47E8
TEST(SpiDevice, TransferReturnsScriptedReplyBytes)
{
    FakeSpiDevice device;
    device.setReply({platform_test::kReplyFirst, platform_test::kReplySecond,
                     platform_test::kReplyThird});
    const std::vector<std::uint8_t> out{platform_test::kValueFirst,
                                        platform_test::kValueSecond,
                                        platform_test::kValueThird};
    std::vector<std::uint8_t> in(platform_test::kValueLength);
    const auto count = device.transfer(out, in);
    ASSERT_TRUE(count.has_value());
    EXPECT_EQ(*count, platform_test::kValueLength);
    const std::vector<std::uint8_t> expected{platform_test::kReplyFirst,
                                             platform_test::kReplySecond,
                                             platform_test::kReplyThird};
    EXPECT_EQ(in, expected);
}

// uses-cert: stamp GOLD 940E-3578-A9F4-C435
TEST(SpiDevice, ShortReplyReturnsOnlyTheBytesReceived)
{
    FakeSpiDevice device;
    device.setReply({platform_test::kReplyFirst});
    const std::vector<std::uint8_t> out{platform_test::kValueFirst};
    std::vector<std::uint8_t> in(platform_test::kValueLength);
    const auto count = device.transfer(out, in);
    ASSERT_TRUE(count.has_value());
    EXPECT_EQ(*count, 1U);
    EXPECT_EQ(in.front(), platform_test::kReplyFirst);
}

// uses-cert: stamp GOLD 8D84-AE41-FF31-7631
TEST(SpiDevice, SentBytesAreRecorded)
{
    FakeSpiDevice device;
    const std::vector<std::uint8_t> out{platform_test::kValueFirst,
                                        platform_test::kValueSecond};
    std::vector<std::uint8_t> in(platform_test::kValueLength);
    (void)device.transfer(out, in);
    EXPECT_EQ(device.sent(), out);
}

// uses-cert: stamp GOLD DB22-AE28-E4A1-BB74
TEST(SpiDevice, ChipSelectIsReleasedAfterForcedError)
{
    FakeSpiDevice device;
    device.failNext(PlatformError::Busy);
    const std::vector<std::uint8_t> out{platform_test::kValueFirst};
    std::vector<std::uint8_t> in(platform_test::kValueLength);
    const auto result = device.transfer(out, in);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), PlatformError::Busy);
    EXPECT_TRUE(device.chipSelectReleased());
}
