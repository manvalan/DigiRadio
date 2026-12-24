// uses-cert: stamp-file GOLD 8641-C104-333E-8C7E
/// @file
/// Tests of the translation of ESP-IDF results into board results.

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>

#include "platform/byte_count.hpp"
#include "platform/platform_error.hpp"
#include "platform_shell/error_mapping.hpp"
#include "platform_shell/esp_code_constants.hpp"

namespace platform_shell {
namespace {

using platform::PlatformError;

/// What a UART call returns when it fails.
constexpr auto kFailedCount = static_cast<std::int32_t>(EspCode::Fail);

// uses-cert: stamp GOLD 74F2-9CE7-808B-A2C2
TEST(ErrorMapping, TimeoutCodeIsTimeout)
{
    EXPECT_EQ(toPlatformError(EspCode::Timeout), PlatformError::Timeout);
}

// uses-cert: stamp GOLD 491A-4112-3825-D167
TEST(ErrorMapping, NotFoundCodeIsNack)
{
    EXPECT_EQ(toPlatformError(EspCode::NotFound), PlatformError::Nack);
}

// uses-cert: stamp GOLD 16EA-E001-7C8B-F9A5
TEST(ErrorMapping, InvalidArgumentCodeIsBadArgument)
{
    EXPECT_EQ(
        toPlatformError(EspCode::InvalidArg), PlatformError::BadArgument);
}

// uses-cert: stamp GOLD 2BBC-E510-8634-0B9D
TEST(ErrorMapping, InvalidStateCodeIsBusy)
{
    EXPECT_EQ(toPlatformError(EspCode::InvalidState), PlatformError::Busy);
}

// uses-cert: stamp GOLD FEDA-2200-2C52-0744
TEST(ErrorMapping, OtherCodeIsDriver)
{
    EXPECT_EQ(toPlatformError(EspCode::Fail), PlatformError::Driver);
}

// uses-cert: stamp GOLD B479-04E6-EA8B-D5ED
TEST(ErrorMapping, SuccessCodeIsOkStatus)
{
    EXPECT_TRUE(statusOf(EspCode::Ok).has_value());
}

// uses-cert: stamp GOLD D0A4-8775-3C9F-A64B
TEST(ErrorMapping, FailedCodeIsStatusWithItsError)
{
    const auto status = statusOf(EspCode::Timeout);
    ASSERT_FALSE(status.has_value());
    EXPECT_EQ(status.error(), PlatformError::Timeout);
}

// uses-cert: stamp GOLD FF4D-8D64-5CEA-A8FC
TEST(ErrorMapping, SentCountIsReturned)
{
    EXPECT_EQ(sentBytes(2), platform::byteCount(2));
}

// uses-cert: stamp GOLD 451F-C89B-FC12-F323
TEST(ErrorMapping, NegativeSentCountIsDriver)
{
    EXPECT_EQ(sentBytes(kFailedCount).error(), PlatformError::Driver);
}

// uses-cert: stamp GOLD 75BB-CA27-6BC3-A572
TEST(ErrorMapping, ReceivedCountIsReturned)
{
    EXPECT_EQ(receivedBytes(1), platform::byteCount(1));
}

// uses-cert: stamp GOLD 425C-901C-264B-F501
TEST(ErrorMapping, NothingReceivedIsTimeout)
{
    EXPECT_EQ(receivedBytes(0).error(), PlatformError::Timeout);
}

// uses-cert: stamp GOLD FFB6-6E61-86A2-9C94
TEST(ErrorMapping, NegativeReceivedCountIsDriver)
{
    EXPECT_EQ(receivedBytes(kFailedCount).error(), PlatformError::Driver);
}

// uses-cert: stamp GOLD E9CF-6DEE-6EC8-6333
TEST(ErrorMapping, InvalidResponseWithoutProbeIsDriver)
{
    EXPECT_EQ(
        toPlatformError(EspCode::InvalidResponse), PlatformError::Driver);
}

// uses-cert: stamp GOLD 77DD-400B-16EF-1DB7
TEST(ErrorMapping, RefusedTransferToASilentAddressIsNack)
{
    EXPECT_EQ(
        classifyFailedTransfer(EspCode::InvalidResponse, EspCode::NotFound),
        PlatformError::Nack);
}

// uses-cert: stamp GOLD 1068-2F3D-8E5A-909D
TEST(ErrorMapping, RefusedTransferOnAHungBusIsTimeout)
{
    EXPECT_EQ(
        classifyFailedTransfer(EspCode::InvalidResponse, EspCode::Timeout),
        PlatformError::Timeout);
}

// uses-cert: stamp GOLD A2AF-DD6B-EDD7-737F
TEST(ErrorMapping, RefusedTransferOfAnAnsweringDeviceIsDriver)
{
    EXPECT_EQ(classifyFailedTransfer(EspCode::InvalidResponse, EspCode::Ok),
        PlatformError::Driver);
}

// uses-cert: stamp GOLD 80AC-CD5C-D6B6-72A7
TEST(ErrorMapping, AnotherTransferCodeIgnoresTheProbe)
{
    EXPECT_EQ(
        classifyFailedTransfer(EspCode::InvalidState, EspCode::NotFound),
        PlatformError::Busy);
}

}  // namespace
}  // namespace platform_shell
