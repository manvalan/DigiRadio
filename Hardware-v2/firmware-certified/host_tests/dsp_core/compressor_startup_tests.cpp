// uses-cert: stamp-file GOLD 98D0-113E-051B-F517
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
// uses-cert: stamp GOLD 9207-76D9-6F30-4313
bool inCurves(const Loaded& loaded)
{
    return std::ranges::any_of(dsp::test::kCompressorTables,
        [&loaded](std::uint16_t table) {
            return loaded.cell >= table
                && loaded.cell <= table + dsp::test::kExtraWord;
        });
}

/// True for a master volume cell.
// uses-cert: stamp GOLD 09D9-65C4-11A4-26C1
bool isMasterVolume(const Loaded& loaded)
{
    return loaded.cell == dsp::test::kMasterVolLeftCell
        || loaded.cell == dsp::test::kMasterVolRightCell;
}

/// Transfers of a healthy start-up.
// uses-cert: stamp GOLD 4B82-04B2-BA09-0996
std::size_t startupCalls()
{
    Bench bench;
    bench.step();
    return dsp::test::busCalls(bench);
}

/// A failed start-up is published with its cause, and neither the volume nor
/// an unmute gets through: the output stays silent.
// uses-cert: stamp GOLD D230-5F71-930B-7A01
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
// uses-cert: stamp GOLD C24B-5FEF-F49C-A6E6
TEST(CompressorStartup, LoadsTheV1CurveAfterTheDownload)
{
    Bench bench;
    bench.step();
    EXPECT_EQ(bench.service.state(), dsp::DspState::Running);
    dsp::test::expectTables(bench, dsp::test::kFactoryProbe);
}

/// A volume asked for before the chip is up is written after the curve.
// uses-cert: stamp GOLD FEEC-28A4-3EC3-60C7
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
// uses-cert: stamp GOLD 4F31-CAA4-C66A-1343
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
// uses-cert: stamp GOLD 6BB4-CC29-F664-6591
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
// uses-cert: stamp GOLD 913E-8FB4-E951-0108
TEST(CompressorStartup, WordThatDoesNotReadBackStaysSilent)
{
    TaskBench bench;
    bench.board.bus.corrupt(static_cast<std::uint16_t>(
        dsp::test::kCompressorTables.front() + 1));
    bench.task.tick();
    expectSilentFailure(bench, dsp::DspError::Unhealthy);
}
