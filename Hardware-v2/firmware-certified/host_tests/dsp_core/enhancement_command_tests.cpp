// uses-cert: stamp-file GOLD 321B-28E2-954E-2993
/// @file
/// Host tests of the bass enhancer, bass boost and spread commands.

#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

#include "compressor_probe.hpp"
#include "dsp/cell_read.hpp"
#include "dsp/dsp_task_tick.hpp"
#include "dsp_test_constants.hpp"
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
// uses-cert: stamp GOLD D7B9-14FE-79ED-232F
TEST(EnhancementCommand, LevelsOutsideTheRangeAreRefused)
{
    EXPECT_FALSE(dsp::EnhanceLevel::make(dsp::test::kLevelOver));
    EXPECT_FALSE(dsp::EnhanceLevel::make(dsp::test::kLevelUnder));
    EXPECT_FALSE(dsp::BassIntensity::make(dsp::test::kIntensityOver));
    EXPECT_FALSE(dsp::BassIntensity::make(dsp::test::kLevelUnder));
    EXPECT_TRUE(dsp::BassIntensity::make(dsp::test::kIntensityDouble));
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
// uses-cert: stamp GOLD C4DD-D02E-2C4F-9DB2
TEST(EnhancementCommand, BassBoostMutesAroundTheTable)
{
    TaskBench bench;
    bench.task.tick();
    const auto started = dsp::test::loadedCells(bench.board.bus).size();
    ASSERT_TRUE(bench.served(dsp::SetBassBoost{level(0)}));
    const std::vector<std::int32_t> closedOpen{0, dsp::test::kUnityCell};
    EXPECT_EQ(dsp::test::wordsOf(
                  bench.board.bus, dsp::test::kSourceMuteLeftCell),
              closedOpen);
    const auto cells = dsp::test::loadedCells(bench.board.bus);
    EXPECT_EQ(cells.at(started).cell, dsp::test::kSourceMuteLeftCell);
    EXPECT_EQ(cells.back().cell, dsp::test::kSourceMuteRightCell);
}

/// A mute the user asked for stays.
// uses-cert: stamp GOLD FD82-C053-86B8-2444
TEST(EnhancementCommand, BassBoostKeepsTheUsersMute)
{
    TaskBench bench;
    ASSERT_TRUE(bench.served(dsp::Mute{}));
    ASSERT_TRUE(bench.served(dsp::SetBassBoost{level(0)}));
    EXPECT_EQ(held(bench, dsp::test::kSourceMuteLeftCell), 0);
}

/// A failed write leaves the source muted and reports the failure.
// uses-cert: stamp GOLD FA13-2272-14EF-ABEE
TEST(EnhancementCommand, BassBoostFailureLeavesTheSourceMuted)
{
    TaskBench bench;
    bench.task.tick();
    bench.board.bus.failOnCall(
        dsp::test::busCalls(bench) + dsp::test::kWritesBeforeTable);
    EXPECT_EQ(bench.served(dsp::SetBassBoost{level(0)}).error(),
              dsp::DspError::Spi);
    EXPECT_EQ(held(bench, dsp::test::kSourceMuteLeftCell), 0);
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

/// The enhancer: switch and intensity.
// uses-cert: stamp GOLD 6693-F467-6D66-9183
TEST(EnhancementCommand, BassEnhancerSwitchAndIntensity)
{
    TaskBench bench;
    const auto twice =
        dsp::BassIntensity::make(dsp::test::kIntensityDouble).value();
    ASSERT_TRUE(bench.served(
        dsp::SetBassEnhancer{dsp::BassEnhancerMode::Off, twice}));
    EXPECT_EQ(held(bench, dsp::test::kEnhancerSwitchCell), 0);
    EXPECT_EQ(held(bench, dsp::test::kEnhancerIntensityCell),
              dsp::test::kEnhancerDoubleIntensity);
    ASSERT_TRUE(bench.served(
        dsp::SetBassEnhancer{dsp::BassEnhancerMode::On, twice}));
    EXPECT_EQ(held(bench, dsp::test::kEnhancerSwitchCell),
              dsp::test::kUnityCell);
}

/// The snapshot shows what the chip holds, also after a change.
// uses-cert: stamp GOLD CCD1-8151-DBAB-F70D
TEST(EnhancementCommand, SnapshotShowsTheLevelsReadBack)
{
    TaskBench bench;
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
