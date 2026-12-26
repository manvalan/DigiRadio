// uses-cert: stamp-file GOLD 96C5-448B-2459-D696
/// @file
/// Host tests of the mixer state the DSP task reads from the chip.

#include <gtest/gtest.h>

#include "dsp/audio_constants.hpp"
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

}  // namespace

/// The levels given to the inputs are shown as given.
// uses-cert: stamp GOLD 3655-46AD-E74B-107F
TEST(MixerChipState, ShowsTheLevelsOfTheInputs)
{
    TaskBench bench;
    hold(bench, dsp::kOutputMuteCells, dsp::kMuteOpen);
    ASSERT_TRUE(bench.served(dsp::PathCommand{dsp::SetSourceTrim{
        dsp::TrimInput::Bluetooth,
        dsp::TrimGain::make(dsp::test::kHighestTrimDb).value()}}));
    const auto held = bench.snapshot.mixer();
    ASSERT_TRUE(held);
    EXPECT_DOUBLE_EQ(held->trims[0].decibels(), 0);
    EXPECT_DOUBLE_EQ(held->trims[1].decibels(), dsp::test::kHighestTrimDb);
    EXPECT_DOUBLE_EQ(held->trims[2].decibels(), 0);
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
