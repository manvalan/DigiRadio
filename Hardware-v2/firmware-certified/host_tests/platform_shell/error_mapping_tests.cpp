// uses-cert: stamp-file GOLD B981-1DB2-BE20-8B31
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

// uses-cert: stamp GOLD BD5F-77CD-1EF9-A4D5
TEST(ErrorMapping, TimeoutCodeIsTimeout)
{
    EXPECT_EQ(toPlatformError(EspCode::Timeout), PlatformError::Timeout);
}

// uses-cert: stamp GOLD 9D5C-29DD-EB38-3850
TEST(ErrorMapping, NotFoundCodeIsNack)
{
    EXPECT_EQ(toPlatformError(EspCode::NotFound), PlatformError::Nack);
}

// uses-cert: stamp GOLD 6FC8-F542-A29A-47B6
TEST(ErrorMapping, InvalidArgumentCodeIsBadArgument)
{
    EXPECT_EQ(
        toPlatformError(EspCode::InvalidArg), PlatformError::BadArgument);
}

// uses-cert: stamp GOLD 18FA-3917-B450-0DE3
TEST(ErrorMapping, InvalidStateCodeIsBusy)
{
    EXPECT_EQ(toPlatformError(EspCode::InvalidState), PlatformError::Busy);
}

// uses-cert: stamp GOLD 3EBC-677F-B9F6-1C58
TEST(ErrorMapping, OtherCodeIsDriver)
{
    EXPECT_EQ(toPlatformError(EspCode::Fail), PlatformError::Driver);
}

// uses-cert: stamp GOLD EEC8-E7DA-7A68-B60D
TEST(ErrorMapping, SuccessCodeIsOkStatus)
{
    EXPECT_TRUE(statusOf(EspCode::Ok).has_value());
}

// uses-cert: stamp GOLD 9BC4-3AD2-643C-5A24
TEST(ErrorMapping, FailedCodeIsStatusWithItsError)
{
    const auto status = statusOf(EspCode::Timeout);
    ASSERT_FALSE(status.has_value());
    EXPECT_EQ(status.error(), PlatformError::Timeout);
}

// uses-cert: stamp GOLD 7345-9FDC-B1C0-220F
TEST(ErrorMapping, SentCountIsReturned)
{
    EXPECT_EQ(sentBytes(2), platform::byteCount(2));
}

// uses-cert: stamp GOLD A804-A15E-5AAC-C54E
TEST(ErrorMapping, NegativeSentCountIsDriver)
{
    EXPECT_EQ(sentBytes(kFailedCount).error(), PlatformError::Driver);
}

// uses-cert: stamp GOLD E483-0047-F3EA-F0B4
TEST(ErrorMapping, ReceivedCountIsReturned)
{
    EXPECT_EQ(receivedBytes(1), platform::byteCount(1));
}

// uses-cert: stamp GOLD 41B1-520B-6730-7FA4
TEST(ErrorMapping, NothingReceivedIsTimeout)
{
    EXPECT_EQ(receivedBytes(0).error(), PlatformError::Timeout);
}

// uses-cert: stamp GOLD 7448-D8D1-271F-955B
TEST(ErrorMapping, NegativeReceivedCountIsDriver)
{
    EXPECT_EQ(receivedBytes(kFailedCount).error(), PlatformError::Driver);
}

// uses-cert: stamp GOLD DC3F-0FB3-CD9D-A14D
TEST(ErrorMapping, InvalidResponseWithoutProbeIsDriver)
{
    EXPECT_EQ(
        toPlatformError(EspCode::InvalidResponse), PlatformError::Driver);
}

// uses-cert: stamp GOLD 09FD-03D8-49BF-C119
TEST(ErrorMapping, RefusedTransferToASilentAddressIsNack)
{
    EXPECT_EQ(
        classifyFailedTransfer(EspCode::InvalidResponse, EspCode::NotFound),
        PlatformError::Nack);
}

// uses-cert: stamp GOLD 1DE7-8167-06A9-933E
TEST(ErrorMapping, RefusedTransferOnAHungBusIsTimeout)
{
    EXPECT_EQ(
        classifyFailedTransfer(EspCode::InvalidResponse, EspCode::Timeout),
        PlatformError::Timeout);
}

// uses-cert: stamp GOLD AEB9-3636-D204-736F
TEST(ErrorMapping, RefusedTransferOfAnAnsweringDeviceIsDriver)
{
    EXPECT_EQ(classifyFailedTransfer(EspCode::InvalidResponse, EspCode::Ok),
        PlatformError::Driver);
}

// uses-cert: stamp GOLD 6A55-B8C0-4BE5-8A45
TEST(ErrorMapping, AnotherTransferCodeIgnoresTheProbe)
{
    EXPECT_EQ(
        classifyFailedTransfer(EspCode::InvalidState, EspCode::NotFound),
        PlatformError::Busy);
}

}  // namespace
}  // namespace platform_shell
