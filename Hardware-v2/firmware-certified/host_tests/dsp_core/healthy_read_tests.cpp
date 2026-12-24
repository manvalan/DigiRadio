// uses-cert: stamp-file GOLD 30FB-0F08-38C1-2E10
/// @file
/// Host tests of the rules that decide whether a register read proves
/// anything: a silent chip never passes.

#include <cstdint>

#include <gtest/gtest.h>

#include "dsp/healthy_read.hpp"
#include "core_status_test_constants.hpp"
#include "dsp_test_constants.hpp"

namespace {

using Raw = std::expected<std::uint16_t, dsp::DspError>;

/// A bus failure as the transport reports it.
// uses-cert: stamp GOLD 03C3-2173-EAFD-9370
Raw busFailure()
{
    return std::unexpected(dsp::DspError::Spi);
}

}  // namespace

/// An ordinary value is let through unchanged.
// uses-cert: stamp GOLD 1215-A710-B36E-FC16
TEST(HealthyRead, OrdinaryValueIsKept)
{
    const auto read = dsp::healthyRead(Raw{dsp::test::kOtherHealthy});
    ASSERT_TRUE(read.has_value());
    EXPECT_EQ(*read, dsp::test::kOtherHealthy);
}

/// 0x0000 is what a chip in reset or unpowered reads: never a pass.
// uses-cert: stamp GOLD 9705-D1F4-ADAB-3E2A
TEST(HealthyRead, AllZeroIsUnhealthy)
{
    const auto read = dsp::healthyRead(Raw{dsp::test::kSilentLow});
    ASSERT_FALSE(read.has_value());
    EXPECT_EQ(read.error(), dsp::DspError::Unhealthy);
}

/// 0xFFFF is what a floating MISO reads: never a pass.
// uses-cert: stamp GOLD A0DA-2748-E4EF-8798
TEST(HealthyRead, AllOnesIsUnhealthy)
{
    const auto read = dsp::healthyRead(Raw{dsp::test::kSilentHigh});
    ASSERT_FALSE(read.has_value());
    EXPECT_EQ(read.error(), dsp::DspError::Unhealthy);
}

/// A bus error keeps its own cause.
// uses-cert: stamp GOLD D2B2-C626-DBA4-9C6E
TEST(HealthyRead, BusErrorIsPassedOn)
{
    const auto read = dsp::healthyRead(busFailure());
    ASSERT_FALSE(read.has_value());
    EXPECT_EQ(read.error(), dsp::DspError::Spi);
}

/// Only PLL_LOCK = 0x0001 passes; the PLL_CTRL0 power-on value 0x0060,
/// which a live chip reads locked or not, never proves a lock.
// uses-cert: stamp GOLD 2D72-F139-F550-49DF
TEST(PllCheck, OnlyTheLockedFlagPasses)
{
    EXPECT_TRUE(dsp::verifyPllLocked(Raw{dsp::test::kPllLocked}).has_value());
    for (const std::uint16_t value :
         {dsp::test::kSilentLow, dsp::test::kSilentHigh,
          dsp::test::kPllCtrl0PowerOn, dsp::test::kNearLocked}) {
        const auto result = dsp::verifyPllLocked(Raw{value});
        ASSERT_FALSE(result.has_value());
    }
}

/// 0x0000 is "not locked", 0xFFFF and reserved bits are unhealthy reads,
/// and a bus error keeps its cause.
// uses-cert: stamp GOLD BAD6-F1C3-8FD3-856F
TEST(PllCheck, CausesAreTold)
{
    EXPECT_EQ(dsp::verifyPllLocked(Raw{dsp::test::kSilentLow}).error(),
              dsp::DspError::PllNoLock);
    EXPECT_EQ(dsp::verifyPllLocked(Raw{dsp::test::kSilentHigh}).error(),
              dsp::DspError::Unhealthy);
    EXPECT_EQ(dsp::verifyPllLocked(Raw{dsp::test::kPllCtrl0PowerOn}).error(),
              dsp::DspError::Unhealthy);
    EXPECT_EQ(dsp::verifyPllLocked(busFailure()).error(),
              dsp::DspError::Spi);
}

/// Running, sleeping and stalled pass, whatever the bits above the state.
// uses-cert: stamp GOLD DC7F-075B-2AE4-B0DB
TEST(CoreCheck, EveryRunningStatePasses)
{
    for (const std::uint16_t word : dsp::test::kRunningCoreWords) {
        EXPECT_TRUE(dsp::verifyCoreRunning(Raw{word}).has_value()) << word;
    }
}

/// Any other state is a core that does not run.
// uses-cert: stamp GOLD 9DCB-1BFB-E6C3-2442
TEST(CoreCheck, OtherStatesDoNotPass)
{
    for (const std::uint16_t word : dsp::test::kIdleCoreWords) {
        const auto result = dsp::verifyCoreRunning(Raw{word});
        ASSERT_FALSE(result.has_value()) << word;
        EXPECT_EQ(result.error(), dsp::DspError::CoreNotRunning) << word;
    }
}

/// A silent chip is unhealthy and a bus error keeps its cause.
// uses-cert: stamp GOLD 1CA2-8B8A-E90F-B5E5
TEST(CoreCheck, SilentAndUnreadNeverPass)
{
    EXPECT_EQ(dsp::verifyCoreRunning(Raw{dsp::test::kSilentHigh}).error(),
              dsp::DspError::Unhealthy);
    EXPECT_EQ(dsp::verifyCoreRunning(Raw{dsp::test::kSilentLow}).error(),
              dsp::DspError::Unhealthy);
    EXPECT_EQ(dsp::verifyCoreRunning(busFailure()).error(),
              dsp::DspError::Spi);
}
