// uses-cert: stamp-file GOLD 2AE2-2C7C-061E-26A5
/// @file
/// Host tests of the HTTP status of a probe outcome.

#include <gtest/gtest.h>

#include "platform/probe_constants.hpp"
#include "platform/probe_http.hpp"

namespace {

using platform::PlatformError;
using platform::probeHttpStatus;

/// HTTP status of a probe that failed with the error.
// uses-cert: stamp GOLD 037E-5918-504B-41D1
int statusOf(PlatformError error)
{
    return probeHttpStatus(std::unexpected(error));
}

}  // namespace

// uses-cert: stamp GOLD 2549-0BE6-7B4A-4A2F
TEST(ProbeHttp, SuccessIsOk)
{
    EXPECT_EQ(probeHttpStatus({}), platform::kHttpOk);
}

// uses-cert: stamp GOLD 6CC8-B8B7-0DC3-423A
TEST(ProbeHttp, RefusedValueIsBadRequest)
{
    EXPECT_EQ(statusOf(PlatformError::BadArgument), platform::kHttpBadRequest);
}

// uses-cert: stamp GOLD B195-6D64-300F-F9EC
TEST(ProbeHttp, HeldPinIsConflict)
{
    EXPECT_EQ(statusOf(PlatformError::Busy), platform::kHttpConflict);
}

// uses-cert: stamp GOLD C9B2-6421-A67A-4238
TEST(ProbeHttp, UnpoweredPinIsConflict)
{
    EXPECT_EQ(statusOf(PlatformError::NotPowered), platform::kHttpConflict);
}

// uses-cert: stamp GOLD DFFD-5F85-0C68-2BAD
TEST(ProbeHttp, AnyOtherFailureIsServerError)
{
    for (const auto error :
         {PlatformError::Timeout, PlatformError::Nack,
          PlatformError::Driver, PlatformError::WrongDevice,
          PlatformError::ChargerNotIdentified}) {
        EXPECT_EQ(statusOf(error), platform::kHttpServerError);
    }
}

// uses-cert: stamp GOLD 1560-5451-6407-C305
TEST(ProbeHttp, OtaInProgressIsConflict)
{
    EXPECT_EQ(statusOf(PlatformError::OtaInProgress),
              platform::kHttpConflict);
}

// uses-cert: stamp GOLD 715B-0114-A915-8CEC
TEST(ProbeHttp, WriteProtectedIsConflict)
{
    EXPECT_EQ(statusOf(PlatformError::WriteProtected),
              platform::kHttpConflict);
}
