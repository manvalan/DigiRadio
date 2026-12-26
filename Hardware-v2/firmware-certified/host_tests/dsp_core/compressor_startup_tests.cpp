// uses-cert: stamp-file GOLD 68C8-3EA3-7F28-ADAB
/// @file
/// Host tests of the compressor curve loaded as part of the DSP start-up.

#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <vector>

#include "compressor_probe.hpp"
#include "dsp_test_constants.hpp"
#include "v6_cell_test_constants.hpp"
#include "safeload_log.hpp"
#include "sent_cells.hpp"
#include "service_bench.hpp"
#include "sound_test_constants.hpp"
#include "task_bench.hpp"

namespace {

using dsp::test::Bench;
using dsp::test::Loaded;
using dsp::test::TaskBench;

/// True for a cell of one of the compressor tables.
// uses-cert: stamp GOLD 6FDF-94F1-5B1E-E816
bool inCurves(const Loaded& loaded)
{
    return std::ranges::any_of(dsp::test::kCompressorTables,
        [&loaded](std::uint16_t table) {
            return loaded.cell >= table
                && loaded.cell <= table + dsp::test::kExtraWord;
        });
}

/// True for a master volume cell.
// uses-cert: stamp GOLD 00D7-461C-A359-4E91
bool isMasterVolume(const Loaded& loaded)
{
    return loaded.cell == dsp::test::kMasterVolLeftCellV6
        || loaded.cell == dsp::test::kMasterVolRightCellV6;
}

/// Transfers of a healthy start-up.
// uses-cert: stamp GOLD C7F9-AA9E-B0D0-A54B
std::size_t startupCalls()
{
    Bench bench;
    bench.step();
    return dsp::test::busCalls(bench);
}

/// A failed start-up is published with its cause, and neither the volume nor
/// an unmute gets through: the output stays silent.
// uses-cert: stamp GOLD 04A7-42F2-4432-DE42
void expectSilentFailure(TaskBench& bench, dsp::DspError cause)
{
    EXPECT_EQ(bench.service.state(), dsp::DspState::Failed);
    EXPECT_EQ(bench.snapshot.latest().lastError, cause);
    EXPECT_FALSE(bench.served(dsp::SetVolumeDb{}));
    EXPECT_FALSE(bench.served(dsp::Unmute{}));
    EXPECT_TRUE(std::ranges::none_of(
        dsp::test::loadedCells(bench.board.bus), isMasterVolume));
}

}  // namespace

/// A successful download ends with the v1 curve in the chip.
// uses-cert: stamp GOLD 245C-0D96-916D-5396
TEST(CompressorStartup, LoadsTheV1CurveAfterTheDownload)
{
    Bench bench;
    bench.step();
    EXPECT_EQ(bench.service.state(), dsp::DspState::Running);
    dsp::test::expectTables(bench, dsp::test::kFactoryProbe);
}

/// A volume asked for before the chip is up is written after the curve.
// uses-cert: stamp GOLD 00BB-C589-45C0-5CD6
TEST(CompressorStartup, TheCurveIsInBeforeAnyVolumeWrite)
{
    TaskBench bench;
    ASSERT_TRUE(bench.served(dsp::SetVolumeDb{}));
    const auto cells = dsp::test::loadedCells(bench.board.bus);
    const auto volume = std::ranges::find_if(cells, isMasterVolume);
    ASSERT_NE(volume, cells.end());
    EXPECT_TRUE(std::any_of(cells.begin(), volume, inCurves));
    EXPECT_TRUE(std::none_of(volume, cells.end(), inCurves));
    dsp::test::expectTables(bench, dsp::test::kFactoryProbe);
}

/// A chip that lost its supply gets the curve again.
// uses-cert: stamp GOLD F0E5-E409-CBC4-B5B0
TEST(CompressorStartup, LoadsTheCurveAgainAfterAnAnalogCycle)
{
    TaskBench bench;
    bench.step();
    bench.board.power.switchOff();
    bench.step();
    for (const std::uint16_t table : dsp::test::kCompressorTables) {
        bench.preload(table, dsp::test::kBypassProbe.first);
    }
    bench.board.power.switchOn();
    bench.step();
    EXPECT_EQ(bench.service.state(), dsp::DspState::Running);
    dsp::test::expectTables(bench, dsp::test::kFactoryProbe);
}

/// A transfer that fails halfway through the curves fails the start-up.
// uses-cert: stamp GOLD CE6D-9DF2-8DA9-DD66
TEST(CompressorStartup, FailureHalfwayStaysSilentAndIsReported)
{
    TaskBench bench;
    bench.board.bus.failOnCall(
        startupCalls() - dsp::test::kCallsBeforeStartupEnd);
    bench.task.tick();
    const auto& tables = dsp::test::kCompressorTables;
    EXPECT_EQ(dsp::test::held(bench, tables.front(), 0),
              dsp::test::kFactoryProbe.first);
    EXPECT_NE(dsp::test::held(bench, tables.back(), 0),
              dsp::test::kFactoryProbe.first);
    expectSilentFailure(bench, dsp::DspError::Spi);
}

/// A word that does not read back fails the start-up too.
// uses-cert: stamp GOLD FFB6-6E92-AD70-13B0
TEST(CompressorStartup, WordThatDoesNotReadBackStaysSilent)
{
    TaskBench bench;
    bench.board.bus.corrupt(static_cast<std::uint16_t>(
        dsp::test::kCompressorTables.front() + 1));
    bench.task.tick();
    expectSilentFailure(bench, dsp::DspError::Unhealthy);
}
