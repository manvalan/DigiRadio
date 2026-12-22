// uses-cert: stamp-file GOLD 24B0-D146-EFF5-6C9D
/// @file
/// The whole test: admission, order of the lines, verdict and restore.

#include <gtest/gtest.h>

#include <algorithm>

#include "atest/audio_test_constants.hpp"
#include "atest/runner.hpp"
#include "fake_board.hpp"

namespace {

using namespace atest;
using atest::fakes::Board;

// uses-cert: stamp GOLD 6652-E4F9-9009-5823
AudioTestReport runOn(Board& board)
{
    AudioTestRunner runner{board.ports};
    return runner.run();
}

// uses-cert: stamp GOLD C457-D701-DB32-12B6
LineResult lineOf(const AudioTestReport& report, AudioLine line)
{
    return report.lines.at(static_cast<std::size_t>(line));
}

// uses-cert: stamp GOLD 05DC-2ABC-2C4B-0859
NotRunReason skipOf(const AudioTestReport& report, AudioLine line)
{
    return std::get<LineNotRun>(lineOf(report, line)).why;
}

/// Volume, output mute and test signal are those of the start.
// uses-cert: stamp GOLD 5825-7D93-DEDA-77D4
void expectAsBefore(const Board& board, const fakes::Sound& before)
{
    EXPECT_EQ(board.sound.volume, before.volume);
    EXPECT_EQ(board.sound.output, before.output);
    EXPECT_EQ(board.sound.signal, before.signal);
    EXPECT_FALSE(board.sound.tunerTone);
}

/// Something other than the usual start, so that restoring is visible.
// uses-cert: stamp GOLD FDD1-F0CF-7B38-253E
fakes::Sound unusual(Board& board)
{
    board.sound.volume = fakes::kOtherVolume;
    board.sound.output = dsp::MuteState::Muted;
    board.sound.signal = dsp::TestSignal::Pink;
    return board.sound;
}

// uses-cert: stamp GOLD 6205-CD87-2639-CC32
TEST(RunnerTest, EveryLinePasses)
{
    Board board;
    const AudioTestReport report = runOn(board);
    EXPECT_EQ(report.overall, Overall::Pass);
    EXPECT_EQ(report.restore, Restore::Done);
    for (const LineResult& line : report.lines) {
        EXPECT_TRUE(std::holds_alternative<LinePass>(line));
    }
    EXPECT_EQ(board.dsp.asked.size(), fakes::kMeasuresOfAFullRun);
    EXPECT_EQ(board.dsp.asked.front().meter.left, dsp::MeterId::RadioLeft);
    EXPECT_EQ(board.dsp.asked.back().meter.left, dsp::MeterId::Esp32Left);
    EXPECT_GT(report.finished, report.started);
}

// uses-cert: stamp GOLD AAF1-11CC-E8B0-D3B8
TEST(RunnerTest, ALineNotRunIsNeverAFullPass)
{
    Board board;
    board.conditions.i2sOn = false;
    const AudioTestReport report = runOn(board);
    EXPECT_EQ(report.overall, Overall::PassWithNotRun);
    EXPECT_EQ(skipOf(report, AudioLine::Esp32ToDsp),
        NotRunReason::I2sOptionOff);
}

// uses-cert: stamp GOLD 0443-1B02-F247-2225
TEST(RunnerTest, PutsEverythingBackAsItWas)
{
    Board board;
    const fakes::Sound before = unusual(board);
    EXPECT_EQ(runOn(board).overall, Overall::Pass);
    expectAsBefore(board, before);
}

/// The lines leave the speaker muted: only the restore opens it again.
// uses-cert: stamp GOLD 4B9F-4CAF-AEDA-57F4
TEST(RunnerTest, ASpeakerThatWasOpenIsOpenedAgain)
{
    Board board;
    const fakes::Sound before = board.sound;
    EXPECT_EQ(runOn(board).restore, Restore::Done);
    expectAsBefore(board, before);
}

// uses-cert: stamp GOLD 1723-D119-BCE3-D282
TEST(RunnerTest, PutsEverythingBackAfterErrors)
{
    Board board;
    const fakes::Sound before = unusual(board);
    board.dsp.script.measureError = dsp::ProbeError::Dsp;
    EXPECT_EQ(runOn(board).overall, Overall::Fail);
    expectAsBefore(board, before);
}

// uses-cert: stamp GOLD 48A7-9C09-3A05-7CDC
TEST(RunnerTest, LosingTheSupplyAbortsAndStillRestores)
{
    Board board;
    const fakes::Sound before = unusual(board);
    board.dsp.script.onArm = [&board] {
        if (board.sound.signal == dsp::TestSignal::Tone) {
            board.conditions.analog = false;
        }
    };
    const AudioTestReport report = runOn(board);
    EXPECT_EQ(report.overall, Overall::Aborted);
    EXPECT_TRUE(std::holds_alternative<LinePass>(
        lineOf(report, AudioLine::RadioToDsp)));
    EXPECT_EQ(skipOf(report, AudioLine::DspToBt), NotRunReason::PowerLost);
    EXPECT_EQ(skipOf(report, AudioLine::Toslink), NotRunReason::PowerLost);
    expectAsBefore(board, before);
}

// uses-cert: stamp GOLD 4F43-EE28-09AF-D9B0
TEST(RunnerTest, ANewPowerUpAborts)
{
    Board board;
    board.dsp.script.onArm = [&board] {
        board.conditions.epoch = core::PowerEpoch::first().next();
    };
    const AudioTestReport report = runOn(board);
    EXPECT_EQ(report.overall, Overall::Aborted);
    EXPECT_EQ(
        skipOf(report, AudioLine::RadioToDsp), NotRunReason::PowerLost);
}

// uses-cert: stamp GOLD 0092-8EA9-94C9-E2C6
TEST(RunnerTest, TheDeadlineAbortsTheLinesLeftAndRestores)
{
    Board board;
    const fakes::Sound before = unusual(board);
    board.dsp.script.onArm = [&board] {
        if (board.dsp.asked.size() == 1) {
            board.clock.wait(fakes::kTooLong);
        }
    };
    const AudioTestReport report = runOn(board);
    EXPECT_EQ(report.overall, Overall::Aborted);
    EXPECT_EQ(skipOf(report, AudioLine::DspToBt), NotRunReason::Deadline);
    expectAsBefore(board, before);
}

// uses-cert: stamp GOLD 2454-A130-4C5C-443F
TEST(RunnerTest, AVolumeThatCannotBeRestoredIsSaid)
{
    Board board;
    board.dsp.script.onArm = [&board] {
        if (board.sound.signal == dsp::TestSignal::Tone) {
            board.volume.broken = true;
        }
    };
    const AudioTestReport report = runOn(board);
    EXPECT_EQ(report.restore, Restore::Failed);
    EXPECT_EQ(report.overall, Overall::Fail);
}

// uses-cert: stamp GOLD 752A-E173-8049-2D94
TEST(RunnerTest, WhileTheToneCannotBeStoppedTheVolumeStaysLow)
{
    Board board;
    board.dsp.script.onArm = [&board] {
        if (board.sound.signal == dsp::TestSignal::Tone) {
            board.dsp.script.commandError = dsp::ProbeError::Dsp;
        }
    };
    const AudioTestReport report = runOn(board);
    EXPECT_EQ(report.restore, Restore::Failed);
    EXPECT_EQ(board.sound.volume, kTestVolume);
}

/// Refused with this reason, and nothing touched.
// uses-cert: stamp GOLD BA05-0D67-7DDB-9FF9
void expectRefused(Board& board, Refusal why)
{
    const fakes::Sound before = board.sound;
    const AudioTestReport report = runOn(board);
    EXPECT_EQ(report.refused, why);
    EXPECT_EQ(report.overall, Overall::Aborted);
    EXPECT_EQ(board.sources.radio.stops, 0);
    EXPECT_TRUE(board.dsp.asked.empty());
    expectAsBefore(board, before);
    EXPECT_EQ(board.clock.passed, core::Delay<core::ms>{0});
}

// uses-cert: stamp GOLD DF3E-53F1-6201-316F
TEST(RunnerTest, RefusesWithoutTheSupplyOrDuringAnUpdate)
{
    Board board;
    board.conditions.analog = false;
    expectRefused(board, Refusal::AnalogOff);
    board.conditions.analog = true;
    board.conditions.updating = true;
    expectRefused(board, Refusal::Updating);
}

// uses-cert: stamp GOLD 8C7B-53A1-8961-28DA
TEST(RunnerTest, RefusesBeforeARestartDuringAFadeOrWithTheBridge)
{
    Board board;
    board.conditions.restarting = true;
    expectRefused(board, Refusal::RestartScheduled);
    board.conditions.restarting = false;
    board.conditions.ramping = true;
    expectRefused(board, Refusal::Fading);
    board.conditions.ramping = false;
    board.conditions.bridge = dsp::BridgeState::Listening;
    expectRefused(board, Refusal::BridgeOpen);
}

// uses-cert: stamp GOLD F102-B1A3-3105-D20C
TEST(RunnerTest, RefusesAChipThatCannotBeProbed)
{
    Board board;
    board.dsp.script.blocked = dsp::DspBlocked::Loading;
    expectRefused(board, Refusal::DspLoading);
    board.dsp.script.blocked = dsp::DspBlocked::Unavailable;
    expectRefused(board, Refusal::DspUnavailable);
}

}  // namespace
