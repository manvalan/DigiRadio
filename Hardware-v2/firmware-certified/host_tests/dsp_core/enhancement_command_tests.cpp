// uses-cert: stamp-file GOLD C846-CA99-76D9-D87A
/// @file
/// Host tests of the bass enhancer, bass boost and spread commands.

#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

#include "compressor_probe.hpp"
#include "dsp/cell_read.hpp"
#include "dsp/dsp_service_constants.hpp"
#include "dsp/dsp_task_tick.hpp"
#include "dsp_test_constants.hpp"
#include "safeload_log.hpp"
#include "sound_test_constants.hpp"
#include "task_bench.hpp"

namespace {

using dsp::test::TaskBench;

/// The word the chip holds in a cell.
// uses-cert: stamp GOLD 63E8-A7E2-FAD0-B527
std::int32_t held(TaskBench& bench, std::uint16_t cell)
{
    return dsp::readCellWord(bench.parts.bus, cell).value();
}

/// A level of the right range.
// uses-cert: stamp GOLD 69D8-7AF4-857D-ABF1
dsp::EnhanceLevel level(int percent)
{
    return dsp::EnhanceLevel::make(percent).value();
}

}  // namespace

/// Outside the range there is no level.
// uses-cert: stamp GOLD 437C-7505-14BB-30C2
TEST(EnhancementCommand, LevelsOutsideTheRangeAreRefused)
{
    EXPECT_FALSE(dsp::EnhanceLevel::make(dsp::test::kLevelOver));
    EXPECT_FALSE(dsp::EnhanceLevel::make(dsp::test::kLevelUnder));
    EXPECT_FALSE(dsp::BassIntensity::make(dsp::test::kIntensityOver));
    EXPECT_FALSE(dsp::BassIntensity::make(dsp::test::kLevelUnder));
    EXPECT_TRUE(dsp::BassIntensity::make(dsp::test::kIntensityDouble));
}

/// Level 0 is a flat filter and curve, level 100 the compiled words.
// uses-cert: stamp GOLD DE7C-FB75-C9F5-0AD1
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
// uses-cert: stamp GOLD E50A-D964-08DB-E478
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
// uses-cert: stamp GOLD 4DF9-2218-EAAF-D211
TEST(EnhancementCommand, BassBoostKeepsTheUsersMute)
{
    TaskBench bench;
    ASSERT_TRUE(bench.served(dsp::Mute{}));
    ASSERT_TRUE(bench.served(dsp::SetBassBoost{level(0)}));
    EXPECT_EQ(held(bench, dsp::test::kSourceMuteLeftCell), 0);
}

/// A failed write reports the failure and takes back the mute it put on.
// uses-cert: stamp GOLD 3027-1248-6047-EB27
TEST(EnhancementCommand, BassBoostFailureReopensTheSource)
{
    TaskBench bench;
    bench.task.tick();
    bench.board.bus.failOnCall(
        dsp::test::busCalls(bench) + dsp::test::kWritesBeforeTable);
    EXPECT_EQ(bench.served(dsp::SetBassBoost{level(0)}).error(),
              dsp::DspError::Spi);
    EXPECT_EQ(held(bench, dsp::test::kSourceMuteLeftCell),
              dsp::test::kUnityCell);
    EXPECT_EQ(held(bench, dsp::test::kSourceMuteRightCell),
              dsp::test::kUnityCell);
    EXPECT_EQ(bench.controls.muteWish(), dsp::MuteState::Passing);
}

/// The mute of the user outlives a failed write too.
// uses-cert: stamp GOLD A2AD-4990-1463-0723
TEST(EnhancementCommand, BassBoostFailureKeepsTheUsersMute)
{
    TaskBench bench;
    ASSERT_TRUE(bench.served(dsp::Mute{}));
    bench.board.bus.failOnCall(
        dsp::test::busCalls(bench) + dsp::test::kWritesBeforeTable);
    ASSERT_FALSE(bench.served(dsp::SetBassBoost{level(0)}));
    EXPECT_EQ(held(bench, dsp::test::kSourceMuteLeftCell), 0);
    EXPECT_EQ(bench.controls.muteWish(), dsp::MuteState::Muted);
}

/// The status says why a level may not be on the chip, until it is.
// uses-cert: stamp GOLD BA1E-ED39-B57B-B9D8
TEST(EnhancementCommand, SnapshotKeepsTheFailureUntilTheWriteIsDone)
{
    TaskBench bench;
    bench.task.tick();
    EXPECT_FALSE(bench.snapshot.latest().enhancements.value().staleCause);
    bench.board.bus.failOnCall(
        dsp::test::busCalls(bench) + dsp::test::kWritesBeforeTable);
    ASSERT_FALSE(bench.served(dsp::SetBassBoost{level(0)}));
    EXPECT_EQ(bench.snapshot.latest().enhancements.value().staleCause,
              dsp::DspError::Spi);
    bench.task.tick();
    bench.board.clock.advance(dsp::kEnhanceRetryWaits.front());
    bench.task.tick();
    EXPECT_FALSE(bench.snapshot.latest().enhancements.value().staleCause);
}

/// The spread scales both of its cells.
// uses-cert: stamp GOLD 798F-0BFB-2C94-BB04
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
// uses-cert: stamp GOLD 674A-75AF-8F01-6DF7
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
// uses-cert: stamp GOLD C37F-9767-E880-139C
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
// uses-cert: stamp GOLD 97CB-F125-34F3-D337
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
