// uses-cert: stamp-file GOLD 3BCA-2CA8-85F0-91E6
/// @file
/// Host tests of the loudness and output mute commands through the task.

#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

#include "dsp/dsp_task_tick.hpp"
#include "dsp_test_constants.hpp"
#include "mailbox_test_constants.hpp"
#include "safeload_log.hpp"
#include "sound_test_constants.hpp"
#include "task_bench.hpp"

namespace {

using dsp::test::kNoWait;
using dsp::test::TaskBench;
using dsp::test::wordsOf;

/// Gives the command to the task and returns its answer.
// uses-cert: stamp GOLD 4BB8-C9D0-704A-CCF5
std::expected<void, dsp::DspError> served(
    TaskBench& bench, dsp::AudioCommand command)
{
    const auto ticket = bench.mailbox.submit(command).value();
    bench.task.tick();
    return bench.mailbox.awaitResult(ticket, kNoWait);
}

}  // namespace

/// Off holds the loudness at 0 dB, also while the volume changes.
// uses-cert: stamp GOLD B7C6-C489-26BB-9BDE
TEST(SoundCommand, LoudnessOffStaysFlatAcrossVolumeChanges)
{
    TaskBench bench;
    ASSERT_TRUE(served(bench, dsp::SetLoudness{dsp::LoudnessMode::Off}));
    ASSERT_TRUE(served(bench, dsp::SetVolumeDb{dsp::test::kMidDb}));
    const auto levels = wordsOf(bench.board.bus, dsp::test::kLoudnessCell);
    ASSERT_FALSE(levels.empty());
    for (const std::int32_t word : levels) {
        EXPECT_EQ(word, dsp::test::kUnityCell);
    }
}

/// On again, the loudness follows the volume the chip holds.
// uses-cert: stamp GOLD 7E4B-5315-F679-4E80
TEST(SoundCommand, LoudnessOnFollowsTheVolume)
{
    TaskBench bench;
    ASSERT_TRUE(served(bench, dsp::SetLoudness{dsp::LoudnessMode::Off}));
    ASSERT_TRUE(served(bench, dsp::SetLoudness{dsp::LoudnessMode::On}));
    const auto levels = wordsOf(bench.board.bus, dsp::test::kLoudnessCell);
    ASSERT_FALSE(levels.empty());
    EXPECT_EQ(levels.back(), dsp::test::kStartWord);
}

/// The output mute closes and opens the two Bluetooth cells and leaves the
/// volume alone.
// uses-cert: stamp GOLD F62B-BEDE-D4B9-68DE
TEST(SoundCommand, OutputMuteLeavesTheVolume)
{
    TaskBench bench;
    ASSERT_TRUE(served(bench, dsp::SetOutputMute{dsp::MuteState::Muted}));
    ASSERT_TRUE(served(bench, dsp::SetOutputMute{dsp::MuteState::Passing}));
    const std::vector<std::int32_t> both{0, dsp::test::kUnityCell};
    EXPECT_EQ(wordsOf(bench.board.bus, dsp::test::kOutputMuteLeftCell), both);
    EXPECT_EQ(wordsOf(bench.board.bus, dsp::test::kOutputMuteRightCell),
              both);
    EXPECT_TRUE(
        wordsOf(bench.board.bus, dsp::test::kMasterVolLeftCell).empty());
}

/// A stopped core refuses both and nothing is written.
// uses-cert: stamp GOLD 6799-3D38-FCC1-4558
TEST(SoundCommand, StoppedCoreWritesNothing)
{
    TaskBench bench;
    bench.task.tick();
    bench.serve(dsp::test::kCoreStatusAddress, dsp::test::kStoppedCore);
    const auto writes = bench.board.bus.writes().size();
    dsp::PathControls paths{{bench.parts.bus, bench.board.delay,
                             bench.parts.probe}};
    const auto outcome =
        paths.run(dsp::SetOutputMute{dsp::MuteState::Muted});
    EXPECT_EQ(outcome.error(), dsp::DspError::CoreNotRunning);
    EXPECT_EQ(bench.board.bus.writes().size(), writes);
}
