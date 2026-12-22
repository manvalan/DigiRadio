// uses-cert: stamp-file GOLD 743B-4677-67B7-6E43
/// @file
/// A test signal that does not go back: retry, reload, mute with fault.

#include <gtest/gtest.h>

#include "atest/audio_test_constants.hpp"
#include "atest/restore_guard.hpp"
#include "atest/runner.hpp"
#include "fake_board.hpp"

namespace {

using namespace atest;
using atest::fakes::Board;

/// A board that plays pink noise, which these restores must bring back.
// uses-cert: stamp GOLD 8875-FF9B-7A78-8D99
class RestoreTest : public ::testing::Test {
protected:
    // uses-cert: stamp GOLD 8292-FE66-9FD7-DD13
    RestoreTest() { board_.sound.signal = dsp::TestSignal::Pink; }

    // uses-cert: stamp GOLD 99A7-A04E-5FE0-D137
    AudioTestReport run()
    {
        AudioTestRunner runner{board_.ports};
        return runner.run();
    }

    /// Volume, mute and signal are those the board had.
    // uses-cert: stamp GOLD E28B-0EF5-C0D7-2612
    void expectAsBefore(const fakes::Sound& before) const
    {
        EXPECT_EQ(board_.sound.volume, before.volume);
        EXPECT_EQ(board_.sound.output, before.output);
        EXPECT_EQ(board_.sound.signal, before.signal);
    }

    Board board_;
};

// uses-cert: stamp GOLD 02D5-8198-63A3-739E
TEST_F(RestoreTest, ASignalThatGoesBackAtARetryNeedsNoReload)
{
    board_.dsp.fault.refusals = kRestoreRetries;
    const fakes::Sound before = board_.sound;
    EXPECT_EQ(run().restore, Restore::Done);
    EXPECT_EQ(board_.dsp.fault.reloads, 0);
    expectAsBefore(before);
}

// uses-cert: stamp GOLD 1C87-0235-F38E-699E
TEST_F(RestoreTest, AStuckSignalMutesTheSpeakerAndReloadsOnce)
{
    board_.dsp.fault.refusals = fakes::kStuckForGood;
    board_.dsp.fault.reloadRefused = true;
    const AudioTestReport report = run();
    EXPECT_EQ(board_.dsp.fault.reloads, 1);
    EXPECT_EQ(board_.dsp.fault.speakerAtReload, dsp::MuteState::Muted);
    EXPECT_EQ(board_.sound.output, dsp::MuteState::Muted);
    EXPECT_EQ(report.restore, Restore::MutedWithFault);
    EXPECT_EQ(report.overall, Overall::Fail);
}

/// The lines leave the speaker muted; a guard that finds it open with the
/// tone on must close it before anything else.
// uses-cert: stamp GOLD FEA4-AE9E-3960-9687
TEST_F(RestoreTest, ATonePlayingOnAnOpenSpeakerIsMutedBeforeTheReload)
{
    const dsp::DspRestorePoint point{
        board_.sound.volume, board_.sound.output, board_.sound.signal};
    board_.sound.signal = dsp::TestSignal::Tone;
    board_.dsp.fault.refusals = fakes::kStuckForGood;
    board_.dsp.fault.reloadRefused = true;
    Restore outcome = Restore::Done;
    {
        const RestoreGuard guard{board_.ports, point, outcome};
    }
    EXPECT_EQ(board_.dsp.fault.speakerAtReload, dsp::MuteState::Muted);
    EXPECT_EQ(board_.sound.output, dsp::MuteState::Muted);
    EXPECT_EQ(outcome, Restore::MutedWithFault);
}

// uses-cert: stamp GOLD 9E68-65C2-680C-4BE2
TEST_F(RestoreTest, AReloadPutsBackTheOpenSpeakerOfTheUser)
{
    board_.dsp.fault.refusals = fakes::kStuckForGood;
    const fakes::Sound before = board_.sound;
    const AudioTestReport report = run();
    EXPECT_EQ(report.restore, Restore::Done);
    EXPECT_EQ(report.overall, Overall::Pass);
    EXPECT_EQ(board_.dsp.fault.reloads, 1);
    expectAsBefore(before);
}

/// The download opens the speaker: the mute the user had is put back.
// uses-cert: stamp GOLD 4E0D-9285-F6AE-F61B
TEST_F(RestoreTest, AReloadPutsBackTheMuteOfTheUser)
{
    board_.sound.output = dsp::MuteState::Muted;
    board_.dsp.fault.refusals = fakes::kStuckForGood;
    const fakes::Sound before = board_.sound;
    EXPECT_EQ(run().restore, Restore::Done);
    expectAsBefore(before);
}

// uses-cert: stamp GOLD 97FA-EAD4-DE39-FD66
TEST_F(RestoreTest, WaitsForTheProgramToBeBack)
{
    board_.dsp.fault.refusals = fakes::kStuckForGood;
    board_.dsp.fault.loadingLooks = fakes::kSomeLooks;
    EXPECT_EQ(run().restore, Restore::Done);
    EXPECT_EQ(board_.dsp.fault.loadingLooks, 0);
}

// uses-cert: stamp GOLD 9A54-DCDA-5958-86FF
TEST_F(RestoreTest, AProgramThatNeverComesBackIsAFault)
{
    board_.dsp.fault.refusals = fakes::kStuckForGood;
    board_.dsp.fault.loadingLooks = fakes::kStuckForGood;
    EXPECT_EQ(run().restore, Restore::MutedWithFault);
    EXPECT_EQ(board_.sound.output, dsp::MuteState::Muted);
}

/// The chip downloads its program by itself at the next power-up.
// uses-cert: stamp GOLD D1CC-C5EE-8D7A-6DF9
TEST_F(RestoreTest, WithoutTheSupplyNothingIsReloaded)
{
    board_.dsp.fault.refusals = fakes::kStuckForGood;
    board_.dsp.script.onArm = [this] { board_.conditions.analog = false; };
    EXPECT_EQ(run().restore, Restore::Failed);
    EXPECT_EQ(board_.dsp.fault.reloads, 0);
}

}  // namespace
