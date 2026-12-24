// uses-cert: stamp-file GOLD 8F3D-CFB1-1AE8-5372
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
// uses-cert: stamp GOLD E678-5AA7-8F2D-8A7D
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

/// A failure halfway reports it and leaves the source muted.
// uses-cert: stamp GOLD 83FC-8399-78B5-25CE
TEST(CompressorCommand, FailureHalfwayLeavesTheSourceMuted)
{
    TaskBench bench;
    bench.task.tick();
    bench.board.bus.failOnCall(
        dsp::test::busCalls(bench) + dsp::test::kCallsIntoTheCurves);
    const auto outcome = bench.served(
        dsp::LoadCompressor{dsp::CompressorProfile::Factory});
    EXPECT_EQ(outcome.error(), dsp::DspError::Spi);
    EXPECT_EQ(held(bench, dsp::test::kSourceMuteLeftCell, 0), 0);
    EXPECT_EQ(bench.controls.muteWish(), dsp::MuteState::Muted);
}

/// A word that does not read back fails the load and keeps the mute.
// uses-cert: stamp GOLD 0B52-8519-A47B-3048
TEST(CompressorCommand, WordThatDoesNotReadBackFails)
{
    TaskBench bench;
    bench.task.tick();
    bench.board.bus.corrupt(dsp::test::kCompressorTables.front());
    const auto outcome = bench.served(
        dsp::LoadCompressor{dsp::CompressorProfile::Factory});
    EXPECT_EQ(outcome.error(), dsp::DspError::Unhealthy);
    EXPECT_EQ(held(bench, dsp::test::kSourceMuteLeftCell, 0), 0);
}
