// uses-cert: stamp-file GOLD 3AB6-E829-185B-7481
/// @file
/// Host tests of the HTTP status of a probe outcome.

#include <gtest/gtest.h>

#include "platform/probe_constants.hpp"
#include "platform/probe_http.hpp"

namespace {

using platform::PlatformError;
using platform::probeHttpStatus;

/// HTTP status of a probe that failed with the error.
// uses-cert: stamp GOLD FBB1-50E7-789A-CD01
int statusOf(PlatformError error)
{
    return probeHttpStatus(std::unexpected(error));
}

}  // namespace

// uses-cert: stamp GOLD 60A9-B5A8-837B-40A0
TEST(ProbeHttp, SuccessIsOk)
{
    EXPECT_EQ(probeHttpStatus({}), platform::kHttpOk);
}

// uses-cert: stamp GOLD E48D-04DD-5664-FC08
TEST(ProbeHttp, RefusedValueIsBadRequest)
{
    EXPECT_EQ(statusOf(PlatformError::BadArgument), platform::kHttpBadRequest);
}

// uses-cert: stamp GOLD 59D3-1F4E-8C91-C926
TEST(ProbeHttp, HeldPinIsConflict)
{
    EXPECT_EQ(statusOf(PlatformError::Busy), platform::kHttpConflict);
}

// uses-cert: stamp GOLD A684-DA18-54D0-6A2D
TEST(ProbeHttp, UnpoweredPinIsConflict)
{
    EXPECT_EQ(statusOf(PlatformError::NotPowered), platform::kHttpConflict);
}

// uses-cert: stamp GOLD C256-5F41-A86F-B90E
TEST(ProbeHttp, AnyOtherFailureIsServerError)
{
    for (const auto error :
         {PlatformError::Timeout, PlatformError::Nack,
          PlatformError::Driver, PlatformError::WrongDevice,
          PlatformError::ChargerNotIdentified}) {
        EXPECT_EQ(statusOf(error), platform::kHttpServerError);
    }
}

// uses-cert: stamp GOLD A9B0-D6B2-9526-11EA
TEST(ProbeHttp, OtaInProgressIsConflict)
{
    EXPECT_EQ(statusOf(PlatformError::OtaInProgress),
              platform::kHttpConflict);
}

// uses-cert: stamp GOLD 99A9-2B7B-2487-22DC
TEST(ProbeHttp, WriteProtectedIsConflict)
{
    EXPECT_EQ(statusOf(PlatformError::WriteProtected),
              platform::kHttpConflict);
}
