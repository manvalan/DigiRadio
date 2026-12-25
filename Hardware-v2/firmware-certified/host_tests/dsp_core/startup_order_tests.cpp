// uses-cert: stamp-file GOLD 3DEB-57AC-7134-CAF7
/// @file
/// Host tests of the order of the DSP start-up: download, compressor curve,
/// wanted equalizer, Running, and only then volume and unmute.

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include "dsp/cell_read.hpp"
#include "dsp_test_constants.hpp"
#include "v6_cell_test_constants.hpp"
#include "eq_test_constants.hpp"
#include "safeload_log.hpp"
#include "sound_test_constants.hpp"
#include "task_bench.hpp"

namespace {

using dsp::test::Loaded;
using dsp::test::TaskBench;

/// True for the first cell of a compressor table.
// uses-cert: stamp GOLD E4E1-6A04-7C1D-F9E4
bool isCurve(const Loaded& loaded)
{
    return std::ranges::find(dsp::test::kCompressorTables, loaded.cell)
        != dsp::test::kCompressorTables.end();
}

/// True for the first cell of the first profile stage in the bank that the
/// first change of a downloaded program fills.
// uses-cert: stamp GOLD 323D-391E-9850-6F75
bool isWantedStage(const Loaded& loaded)
{
    return loaded.cell
        == dsp::v6::kEqBBase.at(dsp::test::kFirstProfileStage);
}

/// True for a master volume cell.
// uses-cert: stamp GOLD E9BA-E55D-4F56-43A0
bool isVolume(const Loaded& loaded)
{
    return loaded.cell == dsp::test::kMasterVolLeftCellV6
        || loaded.cell == dsp::test::kMasterVolRightCellV6;
}

/// A running chip that was given one wanted band.
// uses-cert: stamp GOLD E8D3-277D-0EE8-0971
void wantOneBand(TaskBench& bench)
{
    bench.task.tick();
    dsp::ProfileBands bands;
    bands.stages.front() = dsp::EqBandSetting::make(dsp::test::kRefCenterHz,
                                                    dsp::test::kRefQ,
                                                    dsp::test::kRefGainDb)
                               .value();
    ASSERT_TRUE(bench.served(dsp::ChangeFeature{bands}));
}

/// A chip that was running with one wanted band and lost its supply.
// uses-cert: stamp GOLD B2E5-FA0D-33D2-4935
void wantOneBandThenPowerOff(TaskBench& bench)
{
    wantOneBand(bench);
    bench.board.power.switchOff();
    bench.task.tick();
}

}  // namespace

/// The service alone, with no tick after it, ends a new start-up in Running
/// with the curve and then the wanted equalizer in the chip; volume follows.
// uses-cert: stamp GOLD C8F1-09A8-4E64-3072
TEST(StartupOrder, CurveThenEqualizerThenRunningThenVolume)
{
    TaskBench bench;
    wantOneBandThenPowerOff(bench);
    const auto before = dsp::test::loadedCells(bench.board.bus).size();
    bench.board.power.switchOn();
    bench.step();
    ASSERT_EQ(bench.service.state(), dsp::DspState::Running);
    const auto starting = dsp::test::loadedCells(bench.board.bus);
    const auto stage = std::ranges::find_if(
        starting.begin() + before, starting.end(), isWantedStage);
    ASSERT_NE(stage, starting.end());
    EXPECT_TRUE(std::any_of(starting.begin() + before, stage, isCurve));
    EXPECT_TRUE(std::none_of(stage, starting.end(), isCurve));
    EXPECT_TRUE(std::none_of(
        starting.begin() + before, starting.end(), isVolume));
    ASSERT_TRUE(bench.served(dsp::SetVolumeDb{}));
    const auto after = dsp::test::loadedCells(bench.board.bus);
    EXPECT_TRUE(std::any_of(
        after.begin() + starting.size(), after.end(), isVolume));
}

/// A new download overwrites the bands the chip held: they are written
/// again, although no tick saw the chip away and marked them.
// uses-cert: stamp GOLD F525-F67A-D067-9FF2
TEST(StartupOrder, ANewDownloadGetsTheAppliedBandsAgain)
{
    TaskBench bench;
    wantOneBand(bench);
    const auto cell =
        dsp::v6::kEqBBase.at(dsp::test::kFirstProfileStage);
    ASSERT_EQ(dsp::readCellWord(bench.board.bus, cell).value(),
              dsp::test::kRefWords.front());
    bench.board.power.switchOff();
    bench.step();
    // Stands for the factory word, which the fake's download leaves out.
    bench.preload(cell, 0);
    bench.board.power.switchOn();
    bench.step();
    ASSERT_EQ(bench.service.state(), dsp::DspState::Running);
    EXPECT_EQ(dsp::readCellWord(bench.board.bus, cell).value(),
              dsp::test::kRefWords.front());
}

/// A band that cannot be written leaves the start-up good.
// uses-cert: stamp GOLD 8154-F55A-70BE-AFAD
TEST(StartupOrder, AFailedBandDoesNotFailTheStart)
{
    TaskBench bench;
    wantOneBandThenPowerOff(bench);
    bench.board.power.switchOn();
    bench.board.bus.corrupt(
        dsp::v6::kEqBBase.at(dsp::test::kFirstProfileStage));
    bench.step();
    EXPECT_EQ(bench.service.state(), dsp::DspState::Running);
}
