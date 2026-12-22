// uses-cert: stamp-file GOLD A8ED-8D2F-A327-7CA3
/// @file
/// Host tests of the compressor curve command.

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>

#include "dsp/cell_read.hpp"
#include "dsp/dsp_task_tick.hpp"
#include "dsp_test_constants.hpp"
#include "sound_test_constants.hpp"
#include "task_bench.hpp"

namespace {

using dsp::test::TaskBench;

/// The word the chip holds at a place of a table.
// uses-cert: stamp GOLD C5D8-F537-190F-D149
std::int32_t held(TaskBench& bench, std::uint16_t table, std::size_t at)
{
    const auto cell = static_cast<std::uint16_t>(table + at);
    return dsp::readCellWord(bench.parts.bus, cell).value();
}

/// Every table holds these words at its first, last curve and extra place.
// uses-cert: stamp GOLD 8F37-82EC-620A-C5F1
void expectTables(TaskBench& bench, const dsp::test::CurveProbe& probe)
{
    for (const std::uint16_t table : dsp::test::kCompressorTables) {
        EXPECT_EQ(held(bench, table, 0), probe.first);
        EXPECT_EQ(held(bench, table, dsp::test::kLastPoint), probe.last);
        EXPECT_EQ(held(bench, table, dsp::test::kExtraWord), probe.extra);
    }
}

}  // namespace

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

/// A failure halfway reports it and leaves the source muted.
// uses-cert: stamp GOLD 0885-0698-DAE4-32B6
TEST(CompressorCommand, FailureHalfwayLeavesTheSourceMuted)
{
    TaskBench bench;
    bench.task.tick();
    bench.board.bus.failOnCall(
        bench.board.log.size() + dsp::test::kCallsIntoTheCurves);
    const auto outcome = bench.served(
        dsp::LoadCompressor{dsp::CompressorProfile::Factory});
    EXPECT_EQ(outcome.error(), dsp::DspError::Spi);
    EXPECT_EQ(held(bench, dsp::test::kSourceMuteLeftCell, 0), 0);
    EXPECT_EQ(bench.controls.muteWish(), dsp::MuteState::Muted);
}

/// A word that does not read back fails the load and keeps the mute.
// uses-cert: stamp GOLD 8C30-2C87-7C51-5673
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
