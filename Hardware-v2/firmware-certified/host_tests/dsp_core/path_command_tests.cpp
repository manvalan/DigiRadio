// uses-cert: stamp-file GOLD 57B9-31D6-FEA1-8BC9
/// @file
/// Host tests of the matrix, trim, ducking, test signal and TOSLINK delay
/// commands.

#include <gtest/gtest.h>

#include <cmath>
#include <cstdint>
#include <limits>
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
// uses-cert: stamp GOLD FCCE-F7E5-1622-5127
std::int32_t held(TaskBench& bench, std::uint16_t cell)
{
    return dsp::readCellWord(bench.parts.bus, cell).value();
}

/// The four matrix words the chip holds.
// uses-cert: stamp GOLD 1927-7148-33FA-95A5
std::vector<std::int32_t> matrix(TaskBench& bench)
{
    std::vector<std::int32_t> words;
    for (const std::uint16_t cell : dsp::test::kMatrixCells) {
        words.push_back(held(bench, cell));
    }
    return words;
}

/// A matrix command from plain numbers.
// uses-cert: stamp GOLD A353-9D5D-D95F-8B28
dsp::SetMatrix asking(double balance, double width, dsp::MonoMode mono)
{
    return {{dsp::Balance::make(balance).value(),
             dsp::StereoWidth::make(width).value(), mono}};
}

}  // namespace

/// Values outside their ranges, and NaN, do not exist.
// uses-cert: stamp GOLD BB58-38E0-2CAF-4117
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
// uses-cert: stamp GOLD 3D05-DB5E-EC12-0818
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
// uses-cert: stamp GOLD 4749-2036-611A-F9A3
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

/// A trim writes both cells of its input only.
// uses-cert: stamp GOLD E5B0-A657-C935-E693
TEST(PathCommand, TrimWritesItsInput)
{
    TaskBench bench;
    const auto none = dsp::TrimGain::make(0).value();
    ASSERT_TRUE(bench.served(
        dsp::SetSourceTrim{dsp::TrimInput::Bluetooth, none}));
    EXPECT_EQ(held(bench, dsp::test::kTrimBtLeftCell),
              dsp::test::kUnityCell);
    EXPECT_EQ(held(bench, dsp::test::kTrimBtRightCell),
              dsp::test::kUnityCell);
    EXPECT_EQ(held(bench, dsp::test::kTrimRadioLeftCell), 0);
}

/// Ducking lowers the programme; off puts it back to unity.
// uses-cert: stamp GOLD 802A-B47B-F341-3F39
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
// uses-cert: stamp GOLD 90B7-640A-E51A-A5A7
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
// uses-cert: stamp GOLD EB37-8E15-C521-15DF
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
                  bench.board.bus, dsp::test::kSourceMuteLeftCell),
              closedOpen);
}

/// A delay that fails to be written leaves no mute behind.
// uses-cert: stamp GOLD 8A15-EDA9-45C5-B76D
TEST(PathCommand, ToslinkDelayFailureReopensTheSource)
{
    TaskBench bench;
    bench.task.tick();
    bench.board.bus.failOnCall(
        dsp::test::busCalls(bench) + dsp::test::kCallsBeforeDelayWrite);
    const auto delay =
        dsp::ToslinkDelay::make(dsp::test::kDelayLongest).value();
    EXPECT_EQ(bench.served(dsp::SetToslinkDelay{delay}).error(),
              dsp::DspError::Spi);
    EXPECT_EQ(held(bench, dsp::test::kSourceMuteLeftCell),
              dsp::test::kUnityCell);
    EXPECT_EQ(held(bench, dsp::test::kSourceMuteRightCell),
              dsp::test::kUnityCell);
    EXPECT_EQ(bench.controls.muteWish(), dsp::MuteState::Passing);
}

/// The mute of the user outlives it.
// uses-cert: stamp GOLD 1049-44B8-EF8C-0545
TEST(PathCommand, ToslinkDelayFailureKeepsTheUsersMute)
{
    TaskBench bench;
    ASSERT_TRUE(bench.served(dsp::Mute{}));
    bench.board.bus.failOnCall(
        dsp::test::busCalls(bench) + dsp::test::kCallsBeforeDelayWrite);
    const auto delay =
        dsp::ToslinkDelay::make(dsp::test::kDelayLongest).value();
    ASSERT_FALSE(bench.served(dsp::SetToslinkDelay{delay}));
    EXPECT_EQ(held(bench, dsp::test::kSourceMuteLeftCell), 0);
}
