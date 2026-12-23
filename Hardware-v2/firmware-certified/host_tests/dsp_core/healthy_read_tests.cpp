// uses-cert: stamp-file GOLD AD16-BBFB-0B36-8941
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

/// Only PLL_LOCK = 0x0001 passes; the PLL_CTRL0 power-on value 0x0060,
/// which a live chip reads locked or not, never proves a lock.
// uses-cert: stamp GOLD 063E-D2C2-5A0E-D058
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
// uses-cert: stamp GOLD 8B3B-869A-3B16-AD0D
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
// uses-cert: stamp GOLD 89A7-3283-FC15-CC9C
TEST(CoreCheck, EveryRunningStatePasses)
{
    for (const std::uint16_t word : dsp::test::kRunningCoreWords) {
        EXPECT_TRUE(dsp::verifyCoreRunning(Raw{word}).has_value()) << word;
    }
}

/// Any other state is a core that does not run.
// uses-cert: stamp GOLD C3D3-6B81-97CB-0652
TEST(CoreCheck, OtherStatesDoNotPass)
{
    for (const std::uint16_t word : dsp::test::kIdleCoreWords) {
        const auto result = dsp::verifyCoreRunning(Raw{word});
        ASSERT_FALSE(result.has_value()) << word;
        EXPECT_EQ(result.error(), dsp::DspError::CoreNotRunning) << word;
    }
}

/// A silent chip is unhealthy and a bus error keeps its cause.
// uses-cert: stamp GOLD D0E0-AC16-8D42-E27F
TEST(CoreCheck, SilentAndUnreadNeverPass)
{
    EXPECT_EQ(dsp::verifyCoreRunning(Raw{dsp::test::kSilentHigh}).error(),
              dsp::DspError::Unhealthy);
    EXPECT_EQ(dsp::verifyCoreRunning(Raw{dsp::test::kSilentLow}).error(),
              dsp::DspError::Unhealthy);
    EXPECT_EQ(dsp::verifyCoreRunning(busFailure()).error(),
              dsp::DspError::Spi);
}
