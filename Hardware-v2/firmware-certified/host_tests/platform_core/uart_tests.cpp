// uses-cert: stamp-file GOLD 866F-D691-6834-A607
/// @file
/// Host tests of the UART interface, run through its fake.

#include <cstdint>
#include <vector>

#include <gtest/gtest.h>

#include "bus_test_constants.hpp"
#include "fake_uart.hpp"
#include "platform/bus_constants.hpp"
#include "platform/byte_count.hpp"
#include "platform/platform_error.hpp"

namespace {

using platform::PlatformError;
using platform_test::FakeUart;

/// Timeout that every read in these tests passes to the port.
constexpr platform::RxTimeout kTimeout = platform::RxTimeout::fixed(
    core::Delay<core::ms>{platform_test::kTestTimeoutMs});

}  // namespace

// uses-cert: stamp GOLD 5637-D61F-325E-3305
TEST(Uart, ReadOfEmptyQueueTimesOut)
{
    FakeUart uart;
    std::vector<std::uint8_t> buffer(platform_test::kLargeBufferLength);
    const auto result = uart.read(buffer, kTimeout);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), PlatformError::Timeout);
}

// uses-cert: stamp GOLD E640-D5CF-3617-FB38
TEST(Uart, WrittenBytesAreRecorded)
{
    FakeUart uart;
    const std::vector<std::uint8_t> data{platform_test::kUartByteA,
                                         platform_test::kUartByteB};
    const auto count = uart.write(data);
    ASSERT_TRUE(count.has_value());
    EXPECT_EQ(*count, platform::byteCount(data.size()));
    EXPECT_EQ(uart.written(), data);
}

// uses-cert: stamp GOLD ECC6-C3AD-F586-055D
TEST(Uart, PartialReadReturnsWhatIsQueued)
{
    FakeUart uart;
    uart.queueIncoming({platform_test::kUartByteA,
                        platform_test::kUartByteB});
    std::vector<std::uint8_t> buffer(platform_test::kLargeBufferLength);
    const auto count = uart.read(buffer, kTimeout);
    ASSERT_TRUE(count.has_value());
    EXPECT_EQ(*count, platform::byteCount(2));
    EXPECT_EQ(buffer[0], platform_test::kUartByteA);
    EXPECT_EQ(buffer[1], platform_test::kUartByteB);
}

// uses-cert: stamp GOLD 9B35-8128-C053-AEC3
TEST(Uart, QueuedBytesAreReadOnceThenTimeOut)
{
    FakeUart uart;
    uart.queueIncoming({platform_test::kUartByteC});
    std::vector<std::uint8_t> buffer(platform_test::kValueLength);
    ASSERT_TRUE(uart.read(buffer, kTimeout).has_value());
    const auto again = uart.read(buffer, kTimeout);
    ASSERT_FALSE(again.has_value());
    EXPECT_EQ(again.error(), PlatformError::Timeout);
}
