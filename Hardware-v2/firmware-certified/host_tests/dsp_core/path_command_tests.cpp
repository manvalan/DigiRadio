// uses-cert: stamp-file GOLD 9712-E2A4-1FB2-D1C3
/// @file
/// Host tests of the matrix, trim, ducking, test signal and TOSLINK delay
/// commands.

#include <gtest/gtest.h>

#include <cmath>
#include <cstdint>
#include <limits>
#include <vector>

#include "dsp/cell_read.hpp"
#include "dsp/dsp_task_tick.hpp"
#include "dsp_test_constants.hpp"
#include "v6_cell_test_constants.hpp"
#include "desk_test_constants.hpp"
#include "safeload_log.hpp"
#include "sound_test_constants.hpp"
#include "task_bench.hpp"

namespace {

using dsp::test::TaskBench;

/// The word the chip holds in a cell.
// uses-cert: stamp GOLD E033-775B-4938-14B7
std::int32_t held(TaskBench& bench, std::uint16_t cell)
{
    return dsp::readCellWord(bench.parts.bus, cell).value();
}

/// The four matrix words the chip holds.
// uses-cert: stamp GOLD 7853-DF07-42CD-73E2
std::vector<std::int32_t> matrix(TaskBench& bench)
{
    std::vector<std::int32_t> words;
    for (const std::uint16_t cell : dsp::test::kMatrixCells) {
        words.push_back(held(bench, cell));
    }
    return words;
}

/// A matrix command from plain numbers.
// uses-cert: stamp GOLD 95CA-16FE-647C-DC9E
dsp::SetMatrix asking(double balance, double width, dsp::MonoMode mono)
{
    return {{dsp::Balance::make(balance).value(),
             dsp::StereoWidth::make(width).value(), mono}};
}

}  // namespace

/// Values outside their ranges, and NaN, do not exist.
// uses-cert: stamp GOLD 1A2B-7D45-9E62-F788
TEST(PathValues, RefuseWhatIsOutOfRange)
{
    const double nan = std::numeric_limits<double>::quiet_NaN();
    EXPECT_FALSE(dsp::Balance::make(nan));
    EXPECT_FALSE(dsp::Balance::make(dsp::test::kBalanceOver));
    EXPECT_FALSE(dsp::Balance::make(-dsp::test::kBalanceOver));
    EXPECT_FALSE(dsp::StereoWidth::make(dsp::test::kWidthOver));
    EXPECT_FALSE(dsp::TrimGain::make(dsp::test::kTrimOver));
    EXPECT_FALSE(dsp::TrimGain::make(dsp::test::kTrimUnder));
    EXPECT_FALSE(dsp::DuckDepth::make(dsp::test::kDuckOver));
    EXPECT_FALSE(dsp::DuckDepth::make(dsp::test::kDuckUnder));
    EXPECT_FALSE(dsp::ToslinkDelay::make(dsp::test::kDelayOver));
    EXPECT_FALSE(dsp::ToslinkDelay::make(-dsp::test::kDelayLongest));
    EXPECT_EQ(dsp::ToslinkDelay::make(dsp::test::kDelayLongest)->samples(),
              dsp::test::kDelayLongestSamples);
}

/// Mono puts half of each input on each output, in one safeload.
// uses-cert: stamp GOLD 0534-28F2-4728-91E3
TEST(PathCommand, MonoIsHalfEverywhereInOneSafeload)
{
    TaskBench bench;
    bench.task.tick();
    const auto before = bench.board.bus.writes().size();
    ASSERT_TRUE(bench.served(asking(0, 1, dsp::MonoMode::On)));
    const std::vector<std::int32_t> half(
        dsp::test::kMatrixCells.size(), dsp::test::kHalfFixed);
    EXPECT_EQ(matrix(bench), half);
    EXPECT_EQ(bench.board.bus.writes().size() - before,
              dsp::test::kWritesOfFourWords);
}

/// Full balance to one side silences the other output.
// uses-cert: stamp GOLD FD5B-8859-AC81-05A6
TEST(PathCommand, BalanceSilencesTheOtherSide)
{
    TaskBench bench;
    ASSERT_TRUE(bench.served(asking(1, 1, dsp::MonoMode::Off)));
    const std::vector<std::int32_t> right{0, 0, 0, dsp::test::kUnityCell};
    EXPECT_EQ(matrix(bench), right);
    ASSERT_TRUE(bench.served(asking(-1, 1, dsp::MonoMode::Off)));
    const std::vector<std::int32_t> left{dsp::test::kUnityCell, 0, 0, 0};
    EXPECT_EQ(matrix(bench), left);
}

/// The level of the input heard is written; that of another input is kept
/// until it is heard.
// uses-cert: stamp GOLD 21BD-8655-8EF6-15F6
TEST(PathCommand, TrimWritesTheInputHeard)
{
    TaskBench bench;
    const auto level = dsp::TrimGain::make(dsp::test::kDeskTrimDb).value();
    ASSERT_TRUE(bench.served(
        dsp::SetSourceTrim{dsp::TrimInput::Bluetooth, level}));
    EXPECT_EQ(held(bench, dsp::test::kInputBluetoothLeftCell), 0);
    ASSERT_TRUE(bench.served(
        dsp::SetSourceTrim{dsp::TrimInput::Radio, level}));
    EXPECT_EQ(held(bench, dsp::test::kInputRadioLeftCell),
              dsp::test::kWordDeskTrim);
}

/// Ducking lowers the programme; off puts it back to unity.
// uses-cert: stamp GOLD 65F7-0058-CDC9-68DF
TEST(PathCommand, DuckingLowersAndRestores)
{
    TaskBench bench;
    const auto depth =
        dsp::DuckDepth::make(dsp::test::kHalfGainDb).value();
    ASSERT_TRUE(
        bench.served(dsp::SetDucking{dsp::DuckState::On, depth}));
    EXPECT_NEAR(held(bench, dsp::test::kDuckLeftCell),
                dsp::test::kHalfFixed, dsp::test::kHalfTolerance);
    ASSERT_TRUE(
        bench.served(dsp::SetDucking{dsp::DuckState::Off, depth}));
    EXPECT_EQ(held(bench, dsp::test::kDuckRightCell), dsp::test::kUnityCell);
}

/// Each test signal runs its own source and selects it.
// uses-cert: stamp GOLD D5F0-9281-CE54-4D6F
TEST(PathCommand, TestSignalRunsOneSource)
{
    TaskBench bench;
    ASSERT_TRUE(
        bench.served(dsp::SelectTestSignal{dsp::TestSignal::Tone}));
    EXPECT_EQ(held(bench, dsp::test::kTestSelectCell), 1);
    EXPECT_NE(held(bench, dsp::test::kToneGainCell), 0);
    EXPECT_EQ(held(bench, dsp::test::kNoiseSwitchCell), 0);
    ASSERT_TRUE(
        bench.served(dsp::SelectTestSignal{dsp::TestSignal::Pink}));
    EXPECT_EQ(held(bench, dsp::test::kTestSelectCell), 2);
    EXPECT_EQ(held(bench, dsp::test::kToneGainCell), 0);
    EXPECT_EQ(held(bench, dsp::test::kNoiseSwitchCell),
              dsp::test::kUnityCell);
    ASSERT_TRUE(
        bench.served(dsp::SelectTestSignal{dsp::TestSignal::Programme}));
    EXPECT_EQ(held(bench, dsp::test::kTestSelectCell), 0);
    EXPECT_EQ(held(bench, dsp::test::kNoiseSwitchCell), 0);
}

/// The delay is in samples, the same on both channels, under the mute.
// uses-cert: stamp GOLD 473E-6B7A-C357-45D1
TEST(PathCommand, ToslinkDelayIsWrittenInSamplesUnderTheMute)
{
    TaskBench bench;
    const auto delay =
        dsp::ToslinkDelay::make(dsp::test::kDelayLongest).value();
    ASSERT_TRUE(bench.served(dsp::SetToslinkDelay{delay}));
    EXPECT_EQ(held(bench, dsp::test::kDelayLeftCell),
              dsp::test::kDelayLongestSamples);
    EXPECT_EQ(held(bench, dsp::test::kDelayRightCell),
              dsp::test::kDelayLongestSamples);
    const std::vector<std::int32_t> closedOpen{0, dsp::test::kUnityCell};
    EXPECT_EQ(dsp::test::wordsOf(
                  bench.board.bus, dsp::test::kSourceMuteLeftCellV6),
              closedOpen);
}

/// A delay kept from the record, or asked before a new program, is written
/// on it.
// uses-cert: stamp GOLD B253-DED3-67FB-81C2
TEST(PathCommand, TheKeptToslinkDelayIsWrittenAgain)
{
    TaskBench bench;
    bench.paths.seed(
        dsp::ToslinkDelay::make(dsp::test::kDelayLongest).value());
    ASSERT_TRUE(bench.paths.reapply());
    EXPECT_EQ(held(bench, dsp::test::kDelayLeftCell),
              dsp::test::kDelayLongestSamples);
    const auto written = bench.board.bus.writes().size();
    ASSERT_TRUE(bench.paths.reapply());
    EXPECT_EQ(bench.board.bus.writes().size(), written);
    bench.paths.forget();
    ASSERT_TRUE(bench.paths.reapply());
    EXPECT_GT(bench.board.bus.writes().size(), written);
}
