// uses-cert: stamp-file GOLD 11CB-ECA0-7E9B-7482
/// @file
/// Host tests of the rules that decide whether a register read proves
/// anything: a silent chip never passes.

#include <cstdint>

#include <gtest/gtest.h>

#include "dsp/healthy_read.hpp"
#include "dsp_test_constants.hpp"

namespace {

using Raw = std::expected<std::uint16_t, dsp::DspError>;

/// A bus failure as the transport reports it.
// uses-cert: stamp GOLD F209-021B-A703-370E
Raw busFailure()
{
    return std::unexpected(dsp::DspError::Spi);
}

}  // namespace

/// An ordinary value is let through unchanged.
// uses-cert: stamp GOLD A108-A587-E68A-B6E2
TEST(HealthyRead, OrdinaryValueIsKept)
{
    const auto read = dsp::healthyRead(Raw{dsp::test::kOtherHealthy});
    ASSERT_TRUE(read.has_value());
    EXPECT_EQ(*read, dsp::test::kOtherHealthy);
}

/// 0x0000 is what a chip in reset or unpowered reads: never a pass.
// uses-cert: stamp GOLD 29FD-D855-6EBA-A0C7
TEST(HealthyRead, AllZeroIsUnhealthy)
{
    const auto read = dsp::healthyRead(Raw{dsp::test::kSilentLow});
    ASSERT_FALSE(read.has_value());
    EXPECT_EQ(read.error(), dsp::DspError::Unhealthy);
}

/// 0xFFFF is what a floating MISO reads: never a pass.
// uses-cert: stamp GOLD CEC0-9002-F6F9-A8F4
TEST(HealthyRead, AllOnesIsUnhealthy)
{
    const auto read = dsp::healthyRead(Raw{dsp::test::kSilentHigh});
    ASSERT_FALSE(read.has_value());
    EXPECT_EQ(read.error(), dsp::DspError::Unhealthy);
}

/// A bus error keeps its own cause.
// uses-cert: stamp GOLD 8DA8-9D8A-59FF-336C
TEST(HealthyRead, BusErrorIsPassedOn)
{
    const auto read = dsp::healthyRead(busFailure());
    ASSERT_FALSE(read.has_value());
    EXPECT_EQ(read.error(), dsp::DspError::Spi);
}

/// Only the exact locked value passes the PLL check.
// uses-cert: stamp GOLD EAC1-FA2A-8D3E-FB4B
TEST(PllCheck, OnlyTheLockedValuePasses)
{
    EXPECT_TRUE(dsp::verifyPllLocked(Raw{dsp::test::kPllLocked}).has_value());
    for (const std::uint16_t value :
         {dsp::test::kSilentLow, dsp::test::kSilentHigh,
          dsp::test::kNearLocked}) {
        const auto result = dsp::verifyPllLocked(Raw{value});
        ASSERT_FALSE(result.has_value());
    }
}

/// The silent values give "unhealthy", a wrong value gives "no lock".
// uses-cert: stamp GOLD 5B77-7964-2277-1BD0
TEST(PllCheck, CausesAreTold)
{
    EXPECT_EQ(dsp::verifyPllLocked(Raw{dsp::test::kSilentHigh}).error(),
              dsp::DspError::Unhealthy);
    EXPECT_EQ(dsp::verifyPllLocked(Raw{dsp::test::kNearLocked}).error(),
              dsp::DspError::PllNoLock);
    EXPECT_EQ(dsp::verifyPllLocked(busFailure()).error(),
              dsp::DspError::Spi);
}

/// Only the running value passes the core check; a bus error never does.
// uses-cert: stamp GOLD B4FF-7539-09D2-C8E0
TEST(CoreCheck, OnlyTheRunningValuePasses)
{
    EXPECT_TRUE(
        dsp::verifyCoreRunning(Raw{dsp::test::kCoreRunning}).has_value());
    EXPECT_EQ(dsp::verifyCoreRunning(Raw{dsp::test::kOtherHealthy}).error(),
              dsp::DspError::CoreNotRunning);
    EXPECT_EQ(dsp::verifyCoreRunning(Raw{dsp::test::kSilentLow}).error(),
              dsp::DspError::Unhealthy);
    EXPECT_EQ(dsp::verifyCoreRunning(busFailure()).error(),
              dsp::DspError::Spi);
}
