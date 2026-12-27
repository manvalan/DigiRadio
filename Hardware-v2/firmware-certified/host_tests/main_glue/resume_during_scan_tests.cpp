// uses-cert: stamp-file GOLD 859D-87E1-385A-1A84
/// @file
/// The resume after a power-on of the analog side during a full FM scan
/// (scansione-completa-correzione.md, K6). Characterization of today: the
/// restore tunes the saved station by itself, through the tuner port, while
/// the radio says it is on another channel, as during a scan. Over the
/// queue this is a TuneFm, which ends the scan (scan_command_table_tests).

#include <gtest/gtest.h>

#include <string>

#include "main_glue/main_glue_rig.hpp"
#include "svc/playback_constants.hpp"

namespace {

using glue_test::Board;
using glue_test::Radio;

/// The person listens to the FM station of the tests; it is saved.
// uses-cert: stamp GOLD 7F46-3B06-45FF-8045
void chooseFm(Board& board)
{
    board.dsp.on = true;
    Radio radio(board);
    radio.run(glue_test::kRoundsNotReady);
    api::TuneRequest tune{.band = api::TunerBand::Fm};
    tune.frequencyKhz = glue_test::kFmKhz;
    ASSERT_TRUE(radio.ports.tuner.tune(tune));
    radio.run(glue_test::kManyRounds);
}

/// The radio scans: it says it is on a channel of the scan.
// uses-cert: stamp GOLD CE6A-12A2-55B9-1273
void scanning(Board& board)
{
    api::TunerStatusView& now = board.tuner.script.now;
    now.booted = true;
    now.band = api::TunerBand::Fm;
    now.fm.emplace();
    now.fm->signal.frequencyKhz = glue_test::kScanChannelKhz;
}

/// The tune of the saved station, as the log writes it.
// uses-cert: stamp GOLD 5158-58F1-0BDC-F8E2
std::string savedTune()
{
    return "tune fm " + std::to_string(glue_test::kFmKhz);
}

/// The supply comes back while the DSP still loads and the radio scans.
// The first tune comes while the DSP loads (tuneAhead), a second once
// the DSP answers (restoreStation): neither waits for the scan.
// uses-cert: stamp GOLD E534-AEC3-6EE2-5CAB
TEST(ResumeDuringScan, TodayTheResumeTunesTwiceOverAScan)
{
    Board board;
    chooseFm(board);
    glue_test::powerAgain(board);
    board.dsp.startingCalls = glue_test::kRoundsNotReady;
    scanning(board);
    board.dsp.on = true;
    Radio radio(board);

    radio.run(glue_test::kRoundsNotReady);
    EXPECT_EQ(radio.count(savedTune()), 1);
    radio.run(glue_test::kManyRounds);
    EXPECT_EQ(radio.count(savedTune()), 2);
    EXPECT_EQ(radio.side.jobs.resumeJob.stage(), svc::ResumeStage::Done);
}

/// A radio that answers Busy is asked again, without limit, and the
/// restore ends once it tunes: the retry K7 counts on.
// uses-cert: stamp GOLD 0693-A9CB-674C-68F9
TEST(ResumeDuringScan, ABusyRadioIsAskedAgainUntilItTunes)
{
    Board board;
    chooseFm(board);
    glue_test::powerAgain(board);
    scanning(board);
    board.tuner.script.tuneFailure = api::PortFailure::Busy;
    board.dsp.on = true;
    Radio radio(board);

    radio.run(glue_test::kRoundsToGiveUp);
    EXPECT_GT(radio.count(savedTune()), svc::kResumeTuneAttempts);
    EXPECT_NE(radio.side.jobs.resumeJob.stage(), svc::ResumeStage::Failed);
    board.tuner.script.tuneFailure.reset();
    radio.run(glue_test::kManyRounds);
    EXPECT_EQ(radio.side.jobs.resumeJob.stage(), svc::ResumeStage::Done);
}

}  // namespace
