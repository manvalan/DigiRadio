// uses-cert: stamp-file GOLD 5CF4-8A05-EB92-B669
/// @file
/// Tests of the translation of ESP-IDF results into board results.

#include <gtest/gtest.h>

#include <cstddef>

#include "platform/byte_count.hpp"
#include "platform/platform_error.hpp"
#include "platform_shell/error_mapping.hpp"
#include "platform_shell/esp_code_constants.hpp"

namespace platform_shell {
namespace {

using platform::PlatformError;

// uses-cert: stamp GOLD FE48-9D3F-5214-6357
TEST(ErrorMapping, TimeoutCodeIsTimeout)
{
    EXPECT_EQ(toPlatformError(kEspCodeTimeout), PlatformError::Timeout);
}

// uses-cert: stamp GOLD C1ED-EBC5-0488-DD2F
TEST(ErrorMapping, NotFoundCodeIsNack)
{
    EXPECT_EQ(toPlatformError(kEspCodeNotFound), PlatformError::Nack);
}

// uses-cert: stamp GOLD B183-55E0-61F7-7E1B
TEST(ErrorMapping, InvalidArgumentCodeIsBadArgument)
{
    EXPECT_EQ(
        toPlatformError(kEspCodeInvalidArg), PlatformError::BadArgument);
}

// uses-cert: stamp GOLD 30CB-8484-59B3-A26E
TEST(ErrorMapping, InvalidStateCodeIsBusy)
{
    EXPECT_EQ(toPlatformError(kEspCodeInvalidState), PlatformError::Busy);
}

// uses-cert: stamp GOLD C8E9-EE95-03AF-5668
TEST(ErrorMapping, OtherCodeIsDriver)
{
    EXPECT_EQ(toPlatformError(kEspCodeFail), PlatformError::Driver);
}

// uses-cert: stamp GOLD 28E3-067B-F0E3-9F6C
TEST(ErrorMapping, SuccessCodeIsOkStatus)
{
    EXPECT_TRUE(statusOf(kEspCodeOk).has_value());
}

// uses-cert: stamp GOLD 2DC3-A11C-4D8A-D5B7
TEST(ErrorMapping, FailedCodeIsStatusWithItsError)
{
    const auto status = statusOf(kEspCodeTimeout);
    ASSERT_FALSE(status.has_value());
    EXPECT_EQ(status.error(), PlatformError::Timeout);
}

// uses-cert: stamp GOLD 7345-9FDC-B1C0-220F
TEST(ErrorMapping, SentCountIsReturned)
{
    EXPECT_EQ(sentBytes(2), platform::byteCount(2));
}

// uses-cert: stamp GOLD 4836-B1E5-4EA4-29C2
TEST(ErrorMapping, NegativeSentCountIsDriver)
{
    EXPECT_EQ(sentBytes(kEspCodeFail).error(), PlatformError::Driver);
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

// uses-cert: stamp GOLD 2425-AE3E-245D-D591
TEST(ErrorMapping, NegativeReceivedCountIsDriver)
{
    EXPECT_EQ(receivedBytes(kEspCodeFail).error(), PlatformError::Driver);
}

// uses-cert: stamp GOLD 7254-37A7-5BA3-B7AA
TEST(ErrorMapping, InvalidResponseWithoutProbeIsDriver)
{
    EXPECT_EQ(
        toPlatformError(kEspCodeInvalidResponse), PlatformError::Driver);
}

// uses-cert: stamp GOLD 9263-98B6-AF35-A3A1
TEST(ErrorMapping, RefusedTransferToASilentAddressIsNack)
{
    EXPECT_EQ(
        classifyFailedTransfer(kEspCodeInvalidResponse, kEspCodeNotFound),
        PlatformError::Nack);
}

// uses-cert: stamp GOLD 53FE-BAA5-D136-76D7
TEST(ErrorMapping, RefusedTransferOnAHungBusIsTimeout)
{
    EXPECT_EQ(
        classifyFailedTransfer(kEspCodeInvalidResponse, kEspCodeTimeout),
        PlatformError::Timeout);
}

// uses-cert: stamp GOLD 5E77-36C2-AD31-B8A0
TEST(ErrorMapping, RefusedTransferOfAnAnsweringDeviceIsDriver)
{
    EXPECT_EQ(classifyFailedTransfer(kEspCodeInvalidResponse, kEspCodeOk),
        PlatformError::Driver);
}

// uses-cert: stamp GOLD DFB7-21F1-D79C-7303
TEST(ErrorMapping, AnotherTransferCodeIgnoresTheProbe)
{
    EXPECT_EQ(
        classifyFailedTransfer(kEspCodeInvalidState, kEspCodeNotFound),
        PlatformError::Busy);
}

}  // namespace
}  // namespace platform_shell
