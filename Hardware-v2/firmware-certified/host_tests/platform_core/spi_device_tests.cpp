// uses-cert: stamp-file GOLD C192-E42F-DB9C-48C9
/// @file
/// Host tests of the SPI device interface, run through its fake.

#include <cstdint>
#include <vector>

#include <gtest/gtest.h>

#include "bus_test_constants.hpp"
#include "fake_spi_device.hpp"
#include "platform/byte_count.hpp"
#include "platform/platform_error.hpp"

namespace {

using platform::PlatformError;
using platform_test::FakeSpiDevice;

}  // namespace

// uses-cert: stamp GOLD 54EB-0D1F-9444-F469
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
    EXPECT_EQ(*count, platform::byteCount(platform_test::kValueLength));
    const std::vector<std::uint8_t> expected{platform_test::kReplyFirst,
                                             platform_test::kReplySecond,
                                             platform_test::kReplyThird};
    EXPECT_EQ(in, expected);
}

// uses-cert: stamp GOLD 74AF-F7B8-38D4-0E37
TEST(SpiDevice, ShortReplyReturnsOnlyTheBytesReceived)
{
    FakeSpiDevice device;
    device.setReply({platform_test::kReplyFirst});
    const std::vector<std::uint8_t> out{platform_test::kValueFirst};
    std::vector<std::uint8_t> in(platform_test::kValueLength);
    const auto count = device.transfer(out, in);
    ASSERT_TRUE(count.has_value());
    EXPECT_EQ(*count, platform::byteCount(1));
    EXPECT_EQ(in.front(), platform_test::kReplyFirst);
}

// uses-cert: stamp GOLD 174E-D139-4907-C9F9
TEST(SpiDevice, SentBytesAreRecorded)
{
    FakeSpiDevice device;
    const std::vector<std::uint8_t> out{platform_test::kValueFirst,
                                        platform_test::kValueSecond};
    std::vector<std::uint8_t> in(platform_test::kValueLength);
    (void)device.transfer(out, in);
    EXPECT_EQ(device.sent(), out);
}

// uses-cert: stamp GOLD 59BB-A3FD-1B80-7588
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
