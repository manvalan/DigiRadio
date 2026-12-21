// uses-cert: stamp-file GOLD 1B54-16E3-5DF4-6C6E
/// @file
/// Host tests of the UART interface, run through its fake.

#include <cstdint>
#include <vector>

#include <gtest/gtest.h>

#include "bus_test_constants.hpp"
#include "fake_uart.hpp"
#include "platform/platform_error.hpp"

namespace {

using platform::PlatformError;
using platform_test::FakeUart;

}  // namespace

// uses-cert: stamp GOLD 9CDA-E354-940B-7EEB
TEST(Uart, ReadOfEmptyQueueTimesOut)
{
    FakeUart uart;
    std::vector<std::uint8_t> buffer(platform_test::kLargeBufferLength);
    const auto result = uart.read(buffer, platform_test::kTestTimeoutMs);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), PlatformError::Timeout);
}

// uses-cert: stamp GOLD 3A1E-18AB-B2A3-21BB
TEST(Uart, WrittenBytesAreRecorded)
{
    FakeUart uart;
    const std::vector<std::uint8_t> data{platform_test::kUartByteA,
                                         platform_test::kUartByteB};
    const auto count = uart.write(data);
    ASSERT_TRUE(count.has_value());
    EXPECT_EQ(*count, data.size());
    EXPECT_EQ(uart.written(), data);
}

// uses-cert: stamp GOLD 7ACC-8397-D20C-8820
TEST(Uart, PartialReadReturnsWhatIsQueued)
{
    FakeUart uart;
    uart.queueIncoming({platform_test::kUartByteA,
                        platform_test::kUartByteB});
    std::vector<std::uint8_t> buffer(platform_test::kLargeBufferLength);
    const auto count = uart.read(buffer, platform_test::kTestTimeoutMs);
    ASSERT_TRUE(count.has_value());
    EXPECT_EQ(*count, 2U);
    EXPECT_EQ(buffer[0], platform_test::kUartByteA);
    EXPECT_EQ(buffer[1], platform_test::kUartByteB);
}

// uses-cert: stamp GOLD BBCF-F3EB-C51B-8948
TEST(Uart, QueuedBytesAreReadOnceThenTimeOut)
{
    FakeUart uart;
    uart.queueIncoming({platform_test::kUartByteC});
    std::vector<std::uint8_t> buffer(platform_test::kValueLength);
    ASSERT_TRUE(uart.read(buffer, platform_test::kTestTimeoutMs).has_value());
    const auto again = uart.read(buffer, platform_test::kTestTimeoutMs);
    ASSERT_FALSE(again.has_value());
    EXPECT_EQ(again.error(), PlatformError::Timeout);
}
