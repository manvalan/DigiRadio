// uses-cert: stamp-file GOLD 6B70-3F8D-5579-5753
/// @file
/// Tests of the translation of ESP-IDF results into board results.

#include <gtest/gtest.h>

#include <cstddef>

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

// uses-cert: stamp GOLD 4F06-65E5-54CE-EBEE
TEST(ErrorMapping, SentCountIsReturned)
{
    EXPECT_EQ(sentBytes(2), std::size_t{2});
}

// uses-cert: stamp GOLD 4836-B1E5-4EA4-29C2
TEST(ErrorMapping, NegativeSentCountIsDriver)
{
    EXPECT_EQ(sentBytes(kEspCodeFail).error(), PlatformError::Driver);
}

// uses-cert: stamp GOLD 0A1D-6A8E-89DC-2F40
TEST(ErrorMapping, ReceivedCountIsReturned)
{
    EXPECT_EQ(receivedBytes(1), std::size_t{1});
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

}  // namespace
}  // namespace platform_shell
