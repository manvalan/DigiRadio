// uses-cert: stamp-file GOLD F621-1977-3FC4-FC03
/// @file
/// Host tests of the compressor curve command.

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>

#include "compressor_probe.hpp"
#include "dsp/dsp_task_tick.hpp"
#include "dsp_test_constants.hpp"
#include "sound_test_constants.hpp"
#include "task_bench.hpp"

using dsp::test::expectTables;
using dsp::test::held;
using dsp::test::TaskBench;

/// Factory puts the v1 curve in the four bands of both channels, Bypass
/// puts back the flat tables; the source comes back.
// uses-cert: stamp GOLD 34EB-2CA6-324C-E6FB
TEST(CompressorCommand, LoadsEveryBandOfBothChannels)
{
    TaskBench bench;
    ASSERT_TRUE(bench.served(
        dsp::LoadCompressor{dsp::CompressorProfile::Factory}));
    expectTables(bench, dsp::test::kFactoryProbe);
    EXPECT_EQ(held(bench, dsp::test::kSourceMuteLeftCell, 0),
              dsp::test::kUnityCell);
    ASSERT_TRUE(bench.served(
        dsp::LoadCompressor{dsp::CompressorProfile::Bypass}));
    expectTables(bench, dsp::test::kBypassProbe);
}

/// A failure halfway reports it and takes back the mute it put on.
// uses-cert: stamp GOLD 7661-FD6A-9A0D-6044
TEST(CompressorCommand, FailureHalfwayReopensTheSource)
{
    TaskBench bench;
    bench.task.tick();
    bench.board.bus.failOnCall(
        dsp::test::busCalls(bench) + dsp::test::kCallsIntoTheCurves);
    const auto outcome = bench.served(
        dsp::LoadCompressor{dsp::CompressorProfile::Factory});
    EXPECT_EQ(outcome.error(), dsp::DspError::Spi);
    EXPECT_EQ(held(bench, dsp::test::kSourceMuteLeftCell, 0),
              dsp::test::kUnityCell);
    EXPECT_EQ(bench.controls.muteWish(), dsp::MuteState::Passing);
}

/// The mute of the user outlives a failed load.
// uses-cert: stamp GOLD 1C0D-7091-D2E7-1248
TEST(CompressorCommand, FailureKeepsTheUsersMute)
{
    TaskBench bench;
    ASSERT_TRUE(bench.served(dsp::Mute{}));
    bench.board.bus.failOnCall(
        dsp::test::busCalls(bench) + dsp::test::kCallsIntoTheCurves);
    ASSERT_FALSE(bench.served(
        dsp::LoadCompressor{dsp::CompressorProfile::Factory}));
    EXPECT_EQ(held(bench, dsp::test::kSourceMuteLeftCell, 0), 0);
}

/// A word that does not read back fails the load; the source comes back.
// uses-cert: stamp GOLD 0B12-4719-E9B1-6919
TEST(CompressorCommand, WordThatDoesNotReadBackFails)
{
    TaskBench bench;
    bench.task.tick();
    bench.board.bus.corrupt(dsp::test::kCompressorTables.front());
    const auto outcome = bench.served(
        dsp::LoadCompressor{dsp::CompressorProfile::Factory});
    EXPECT_EQ(outcome.error(), dsp::DspError::Unhealthy);
    EXPECT_EQ(held(bench, dsp::test::kSourceMuteLeftCell, 0),
              dsp::test::kUnityCell);
}
