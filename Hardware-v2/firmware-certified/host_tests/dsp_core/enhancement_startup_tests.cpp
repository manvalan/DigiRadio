// uses-cert: stamp-file GOLD 6C02-B546-5943-D31B
/// @file
/// Host tests of the stereo and bass levels across a program download.

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>

#include "compressor_probe.hpp"
#include "dsp/cell_read.hpp"
#include "dsp/dsp_service_constants.hpp"
#include "dsp/dsp_task_tick.hpp"
#include "safeload_log.hpp"
#include "sound_test_constants.hpp"
#include "task_bench.hpp"

namespace {

using dsp::EnhanceTarget;
using dsp::test::TaskBench;
using dsp::test::wordsOf;

/// A level of the right range.
// uses-cert: stamp GOLD 2DF9-3EBE-9E0A-F37A
dsp::EnhanceLevel level(int percent)
{
    return dsp::EnhanceLevel::make(percent).value();
}

/// Both effects chosen before the tasks start.
// uses-cert: stamp GOLD DAAC-5789-E18E-BEF5
void chooseBoth(TaskBench& bench)
{
    bench.sound.enhancements.seed(
        EnhanceTarget::Spread, level(dsp::test::kLevelHalf));
    bench.sound.enhancements.seed(EnhanceTarget::BassBoost, level(0));
}

/// The word the chip holds in a cell.
// uses-cert: stamp GOLD 72BA-D15C-BF1F-BDDF
std::int32_t held(TaskBench& bench, std::uint16_t cell)
{
    return dsp::readCellWord(bench.parts.bus, cell).value();
}

}  // namespace

/// The levels are on the chip as soon as it is Running, with no tick yet.
// uses-cert: stamp GOLD D802-0D00-DB4D-F848
TEST(EnhancementStartup, ChosenLevelsAreInBeforeRunning)
{
    TaskBench bench;
    chooseBoth(bench);
    bench.step();
    ASSERT_EQ(bench.service.state(), dsp::test::State::Running);
    EXPECT_EQ(held(bench, dsp::test::kSpreadCell),
              dsp::test::kSpreadHalfWord);
    EXPECT_EQ(held(bench, dsp::test::kBassTableLastCell),
              dsp::test::kUnityCell);
}

/// A fresh download gets them again.
// uses-cert: stamp GOLD A347-2DB0-30DF-7914
TEST(EnhancementStartup, ADownloadWritesThemAgain)
{
    TaskBench bench;
    chooseBoth(bench);
    bench.step();
    ASSERT_TRUE(bench.service.beginMaintenance());
    bench.service.endMaintenance();
    bench.step();
    EXPECT_EQ(wordsOf(bench.board.bus, dsp::test::kSpreadCell).size(), 2U);
}

/// An effect never chosen stays as the program has it.
// uses-cert: stamp GOLD F483-C219-9327-C3ED
TEST(EnhancementStartup, NothingChosenNothingWritten)
{
    TaskBench bench;
    bench.task.tick();
    ASSERT_EQ(bench.service.state(), dsp::test::State::Running);
    EXPECT_TRUE(wordsOf(bench.board.bus, dsp::test::kSpreadCell).empty());
    EXPECT_TRUE(
        wordsOf(bench.board.bus, dsp::test::kBassTableLastCell).empty());
    EXPECT_TRUE(
        wordsOf(bench.board.bus, dsp::test::kSourceMuteLeftCell).empty());
}

/// The switch of the bass enhancer is never written.
// uses-cert: stamp GOLD C456-C6B1-FEFA-3BD5
TEST(EnhancementStartup, TheEnhancerSwitchIsNeverWritten)
{
    TaskBench bench;
    chooseBoth(bench);
    bench.task.tick();
    EXPECT_TRUE(
        wordsOf(bench.board.bus, dsp::test::kEnhancerSwitchCell).empty());
}

/// A write that fails does not fail the start-up: the task tries again and
/// the status shows the level.
// uses-cert: stamp GOLD 59A0-B670-8C3A-CE6E
TEST(EnhancementStartup, AFailedWriteIsTriedAgainByTheTask)
{
    TaskBench untouched;
    untouched.step();
    TaskBench bench;
    bench.sound.enhancements.seed(
        EnhanceTarget::Spread, level(dsp::test::kLevelHalf));
    bench.board.bus.failOnCall(dsp::test::busCalls(untouched) + 1);
    bench.step();
    ASSERT_EQ(bench.service.state(), dsp::test::State::Running);
    ASSERT_TRUE(wordsOf(bench.board.bus, dsp::test::kSpreadCell).empty());
    bench.task.tick();
    bench.board.clock.advance(dsp::kEnhanceRetryWaits.front());
    bench.task.tick();
    EXPECT_EQ(held(bench, dsp::test::kSpreadCell),
              dsp::test::kSpreadHalfWord);
    EXPECT_EQ(bench.snapshot.latest().enhancements.value().stereo.percent(),
              dsp::test::kLevelHalf);
}

/// A level set by command is wanted from then on.
// uses-cert: stamp GOLD 5C02-2820-FA11-B48A
TEST(EnhancementStartup, ACommandedLevelSurvivesADownload)
{
    TaskBench bench;
    ASSERT_TRUE(
        bench.served(dsp::SetSpread{level(dsp::test::kLevelHalf)}));
    ASSERT_TRUE(bench.service.beginMaintenance());
    bench.service.endMaintenance();
    bench.step();
    EXPECT_EQ(wordsOf(bench.board.bus, dsp::test::kSpreadCell).size(), 2U);
}

/// The app sends its bass level after every volume change: the second time
/// nothing is muted.
// uses-cert: stamp GOLD 8AAC-CD63-AD8C-B10A
TEST(EnhancementStartup, TheSameBassCommandTwiceMutesOnce)
{
    TaskBench bench;
    ASSERT_TRUE(bench.served(dsp::SetBassBoost{level(0)}));
    const auto mutes =
        wordsOf(bench.board.bus, dsp::test::kSourceMuteLeftCell).size();
    ASSERT_TRUE(bench.served(dsp::SetBassBoost{level(0)}));
    EXPECT_EQ(
        wordsOf(bench.board.bus, dsp::test::kSourceMuteLeftCell).size(),
        mutes);
}
