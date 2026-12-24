// uses-cert: stamp-file GOLD 57FF-E731-81A2-5524
/// @file
/// Host tests of the mixer state the DSP task reads from the chip.

#include <gtest/gtest.h>

#include "dsp/audio_constants.hpp"
#include "dsp/path_constants.hpp"
#include "mixer_chip_test_constants.hpp"
#include "task_bench.hpp"

namespace {

using dsp::test::TaskBench;

/// Puts the same word in both cells of a stereo pair.
// uses-cert: stamp GOLD A177-866E-A5FB-2CA6
void hold(TaskBench& bench, const dsp::StereoCells& cells, std::int32_t word)
{
    bench.preload(cells.left, word);
    bench.preload(cells.right, word);
}

/// Puts a word in the left cell of the trim of an input.
// uses-cert: stamp GOLD C5D7-1F50-587C-1AFD
void holdTrim(TaskBench& bench, dsp::TrimInput input, std::int32_t word)
{
    const auto& cells = dsp::kTrimCells[static_cast<std::size_t>(input)];
    bench.preload(dsp::addressOf(cells.front()), word);
}

}  // namespace

/// Each trim is shown in dB, held within its range.
// uses-cert: stamp GOLD 3194-0426-DB6B-939E
TEST(MixerChipState, IsPublishedAfterTheFirstTick)
{
    TaskBench bench;
    holdTrim(bench, dsp::TrimInput::Radio, dsp::test::kHalfWord);
    holdTrim(bench, dsp::TrimInput::Bluetooth, dsp::test::kEightTimesWord);
    hold(bench, dsp::kOutputMuteCells, dsp::kMuteOpen);
    bench.task.tick();
    const auto held = bench.snapshot.mixer();
    ASSERT_TRUE(held);
    EXPECT_DOUBLE_EQ(held->trims[0].decibels(), dsp::test::kHalfWordDb);
    EXPECT_DOUBLE_EQ(held->trims[1].decibels(), dsp::test::kHighestTrimDb);
    EXPECT_DOUBLE_EQ(held->trims[2].decibels(), dsp::test::kLowestTrimDb);
    EXPECT_EQ(held->outputMute, dsp::MuteState::Passing);
}

/// A command is answered with what it left.
// uses-cert: stamp GOLD C50A-F087-4C78-9850
TEST(MixerChipState, FollowsTheCommands)
{
    TaskBench bench;
    hold(bench, dsp::kOutputMuteCells, dsp::kMuteOpen);
    bench.task.tick();
    ASSERT_TRUE(bench.served(dsp::PathCommand{
        dsp::SetOutputMute{dsp::MuteState::Muted}}));
    ASSERT_TRUE(bench.snapshot.mixer());
    EXPECT_EQ(bench.snapshot.mixer()->outputMute, dsp::MuteState::Muted);
}

/// Without the supply nothing is known.
// uses-cert: stamp GOLD DD7E-12CC-FB41-C297
TEST(MixerChipState, IsDroppedWithTheSupply)
{
    TaskBench bench;
    bench.task.tick();
    bench.board.power.switchOff();
    bench.task.tick();
    EXPECT_FALSE(bench.snapshot.mixer());
}
