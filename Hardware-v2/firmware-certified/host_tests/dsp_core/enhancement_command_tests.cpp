// uses-cert: stamp-file GOLD 38E1-508C-EBF5-84FB
/// @file
/// Host tests of the bass boost and spread commands.

#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

#include "compressor_probe.hpp"
#include "dsp/cell_read.hpp"
#include "dsp/dsp_task_tick.hpp"
#include "dsp_test_constants.hpp"
#include "v6_cell_test_constants.hpp"
#include "safeload_log.hpp"
#include "sound_test_constants.hpp"
#include "task_bench.hpp"

namespace {

using dsp::test::TaskBench;

/// The word the chip holds in a cell.
// uses-cert: stamp GOLD 8A8D-A68D-86E7-821F
std::int32_t held(TaskBench& bench, std::uint16_t cell)
{
    return dsp::readCellWord(bench.parts.bus, cell).value();
}

/// A level of the right range.
// uses-cert: stamp GOLD 477C-7759-7C20-0E14
dsp::EnhanceLevel level(int percent)
{
    return dsp::EnhanceLevel::make(percent).value();
}

}  // namespace

/// Outside the range there is no level.
// uses-cert: stamp GOLD 4513-DCEE-FEDF-E7A6
TEST(EnhancementCommand, LevelsOutsideTheRangeAreRefused)
{
    EXPECT_FALSE(dsp::EnhanceLevel::make(dsp::test::kLevelOver));
    EXPECT_FALSE(dsp::EnhanceLevel::make(dsp::test::kLevelUnder));
}

/// Level 0 is a flat filter and curve, level 100 the compiled words.
// uses-cert: stamp GOLD 48DD-E936-5465-9176
TEST(EnhancementCommand, BassBoostGoesBetweenFlatAndCompiled)
{
    TaskBench bench;
    ASSERT_TRUE(bench.served(dsp::SetBassBoost{level(0)}));
    EXPECT_EQ(held(bench, dsp::test::kBassFilterLeftCell),
              dsp::test::kUnityCell);
    EXPECT_EQ(held(bench, dsp::test::kBassTableLastCell),
              dsp::test::kUnityCell);
    EXPECT_EQ(held(bench, dsp::test::kBassTableRightCell),
              dsp::test::kUnityCell);
    ASSERT_TRUE(
        bench.served(dsp::SetBassBoost{level(dsp::test::kLevelFull)}));
    EXPECT_EQ(held(bench, dsp::test::kBassFilterLeftCell),
              dsp::test::kBassFilterB0Word);
    EXPECT_EQ(held(bench, dsp::test::kBassTableLeftCell),
              dsp::test::kBassTableShippedFirst);
    EXPECT_EQ(held(bench, dsp::test::kBassTableLastCell),
              dsp::test::kBassTableShippedLast);
}

/// The bass boost is written with the source muted and lets it through
/// afterwards.
// uses-cert: stamp GOLD C523-D197-DCAD-54A0
TEST(EnhancementCommand, BassBoostMutesAroundTheTable)
{
    TaskBench bench;
    bench.task.tick();
    const auto started = dsp::test::loadedCells(bench.board.bus).size();
    ASSERT_TRUE(bench.served(dsp::SetBassBoost{level(0)}));
    const std::vector<std::int32_t> closedOpen{0, dsp::test::kUnityCell};
    EXPECT_EQ(dsp::test::wordsOf(
                  bench.board.bus, dsp::test::kSourceMuteLeftCellV6),
              closedOpen);
    const auto cells = dsp::test::loadedCells(bench.board.bus);
    EXPECT_EQ(cells.at(started).cell, dsp::test::kSourceMuteLeftCellV6);
    EXPECT_EQ(cells.back().cell, dsp::test::kSourceMuteRightCellV6);
}

/// A mute the user asked for stays.
// uses-cert: stamp GOLD 0C8A-3787-A64B-8BC0
TEST(EnhancementCommand, BassBoostKeepsTheUsersMute)
{
    TaskBench bench;
    ASSERT_TRUE(bench.served(dsp::Mute{}));
    ASSERT_TRUE(bench.served(dsp::SetBassBoost{level(0)}));
    EXPECT_EQ(held(bench, dsp::test::kSourceMuteLeftCellV6), 0);
}

/// A failed write leaves the source muted and reports the failure.
// uses-cert: stamp GOLD 878D-7EEE-2931-DC31
TEST(EnhancementCommand, BassBoostFailureLeavesTheSourceMuted)
{
    TaskBench bench;
    bench.task.tick();
    bench.board.bus.failOnCall(
        dsp::test::busCalls(bench) + dsp::test::kWritesBeforeTable);
    EXPECT_EQ(bench.served(dsp::SetBassBoost{level(0)}).error(),
              dsp::DspError::Spi);
    EXPECT_EQ(held(bench, dsp::test::kSourceMuteLeftCellV6), 0);
    EXPECT_EQ(bench.controls.muteWish(), dsp::MuteState::Muted);
}

/// The spread scales both of its cells.
// uses-cert: stamp GOLD 2D83-1413-C561-178B
TEST(EnhancementCommand, SpreadScalesLevelAndFilter)
{
    TaskBench bench;
    ASSERT_TRUE(bench.served(dsp::SetSpread{level(0)}));
    EXPECT_EQ(held(bench, dsp::test::kSpreadCell), 0);
    EXPECT_EQ(held(bench, dsp::test::kSpreadAlphaCell), 0);
    ASSERT_TRUE(bench.served(dsp::SetSpread{level(dsp::test::kLevelHalf)}));
    EXPECT_EQ(held(bench, dsp::test::kSpreadCell),
              dsp::test::kSpreadHalfWord);
}

/// The snapshot shows what the chip holds, also after a change.
// uses-cert: stamp GOLD A261-DFBA-36D5-FE0A
TEST(EnhancementCommand, SnapshotShowsTheLevelsReadBack)
{
    TaskBench bench;
    bench.preload(dsp::test::kBypassBassCell, 1);
    bench.task.tick();
    EXPECT_EQ(bench.snapshot.latest().enhancements.value().bass.percent(),
              dsp::test::kLevelFull);
    ASSERT_TRUE(bench.served(dsp::SetSpread{level(dsp::test::kLevelHalf)}));
    EXPECT_EQ(bench.snapshot.latest().enhancements.value().stereo.percent(),
              dsp::test::kLevelHalf);
}

/// A word no level gives is not turned into a level.
// uses-cert: stamp GOLD B565-C7EA-1086-9364
TEST(EnhancementCommand, ImplausibleWordIsUnhealthy)
{
    TaskBench bench;
    bench.board.bus.serve(dsp::test::kSpreadCell,
        {dsp::test::kMinusOneCellBytes.begin(),
         dsp::test::kMinusOneCellBytes.end()});
    bench.task.tick();
    EXPECT_EQ(bench.snapshot.latest().enhancements.error(),
              dsp::DspError::Unhealthy);
}

/// A boost above zero puts its section in the signal; zero takes it out.
// uses-cert: stamp GOLD 61E6-B3AB-14C1-92BB
TEST(EnhancementCommand, BassLevelSwitchesItsSection)
{
    TaskBench bench;
    ASSERT_TRUE(
        bench.served(dsp::SetBassBoost{level(dsp::test::kLevelHalf)}));
    EXPECT_EQ(held(bench, dsp::test::kBypassBassCell),
              dsp::test::kSectionInWord);
    ASSERT_TRUE(bench.served(dsp::SetBassBoost{level(0)}));
    EXPECT_EQ(held(bench, dsp::test::kBypassBassCell), 0);
}

/// The same for the spread.
// uses-cert: stamp GOLD F0FF-723F-19FA-A0AE
TEST(EnhancementCommand, SpreadLevelSwitchesItsSection)
{
    TaskBench bench;
    ASSERT_TRUE(
        bench.served(dsp::SetSpread{level(dsp::test::kLevelHalf)}));
    EXPECT_EQ(held(bench, dsp::test::kBypassSpreadCell),
              dsp::test::kSectionInWord);
    ASSERT_TRUE(bench.served(dsp::SetSpread{level(0)}));
    EXPECT_EQ(held(bench, dsp::test::kBypassSpreadCell), 0);
}

/// The shipped program holds full level words but goes around both sections.
// uses-cert: stamp GOLD F616-AEDC-8EDF-0CC0
TEST(EnhancementCommand, ABypassedSectionIsReadAsLevelZero)
{
    TaskBench bench;
    bench.task.tick();
    const auto levels = bench.snapshot.latest().enhancements.value();
    EXPECT_EQ(levels.bass.percent(), 0);
    EXPECT_EQ(levels.stereo.percent(), 0);
}
