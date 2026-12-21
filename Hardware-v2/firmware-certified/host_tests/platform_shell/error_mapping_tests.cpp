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

TEST(ErrorMapping, TimeoutCodeIsTimeout)
{
    EXPECT_EQ(toPlatformError(kEspCodeTimeout), PlatformError::Timeout);
}

TEST(ErrorMapping, NotFoundCodeIsNack)
{
    EXPECT_EQ(toPlatformError(kEspCodeNotFound), PlatformError::Nack);
}

TEST(ErrorMapping, InvalidArgumentCodeIsBadArgument)
{
    EXPECT_EQ(
        toPlatformError(kEspCodeInvalidArg), PlatformError::BadArgument);
}

TEST(ErrorMapping, InvalidStateCodeIsBusy)
{
    EXPECT_EQ(toPlatformError(kEspCodeInvalidState), PlatformError::Busy);
}

TEST(ErrorMapping, OtherCodeIsDriver)
{
    EXPECT_EQ(toPlatformError(kEspCodeFail), PlatformError::Driver);
}

TEST(ErrorMapping, SuccessCodeIsOkStatus)
{
    EXPECT_TRUE(statusOf(kEspCodeOk).has_value());
}

TEST(ErrorMapping, FailedCodeIsStatusWithItsError)
{
    const auto status = statusOf(kEspCodeTimeout);
    ASSERT_FALSE(status.has_value());
    EXPECT_EQ(status.error(), PlatformError::Timeout);
}

TEST(ErrorMapping, SentCountIsReturned)
{
    EXPECT_EQ(sentBytes(2), std::size_t{2});
}

TEST(ErrorMapping, NegativeSentCountIsDriver)
{
    EXPECT_EQ(sentBytes(kEspCodeFail).error(), PlatformError::Driver);
}

TEST(ErrorMapping, ReceivedCountIsReturned)
{
    EXPECT_EQ(receivedBytes(1), std::size_t{1});
}

TEST(ErrorMapping, NothingReceivedIsTimeout)
{
    EXPECT_EQ(receivedBytes(0).error(), PlatformError::Timeout);
}

TEST(ErrorMapping, NegativeReceivedCountIsDriver)
{
    EXPECT_EQ(receivedBytes(kEspCodeFail).error(), PlatformError::Driver);
}

}  // namespace
}  // namespace platform_shell
