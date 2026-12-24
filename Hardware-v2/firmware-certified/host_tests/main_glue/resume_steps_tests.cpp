// uses-cert: stamp-file GOLD 7F13-0A8D-85F7-8BFA
/// @file
/// The restore never holds the services task: a DAB programme comes back
/// over several rounds, and a radio that never gets there is given up.

#include <gtest/gtest.h>

#include <cstddef>
#include <string>

#include "main_glue/main_glue_rig.hpp"
#include "svc/playback_constants.hpp"

namespace {

using glue_test::Board;
using glue_test::chooseDab;
using glue_test::ensembleLine;
using glue_test::Log;
using glue_test::playLine;
using glue_test::powerAgain;
using glue_test::Radio;
using glue_test::withoutRamp;

/// Calls that wait for the radio among the lines from that one on.
// uses-cert: stamp GOLD 9D75-9457-1E90-B1B6
int radioCalls(const Log& log, std::size_t from)
{
    int calls = 0;
    for (std::size_t at = from; at < log.size(); ++at) {
        calls += log[at].starts_with("tune ") ||
                 log[at].starts_with("play ");
    }
    return calls;
}

/// Runs that many rounds: each waits for the radio once at most, and not
/// in the round that brings the source back.
// uses-cert: stamp GOLD 96C8-199C-A89F-2E1E
void runWatched(Radio& radio, int rounds)
{
    for (int round = 0; round < rounds; ++round) {
        const std::size_t before = withoutRamp(radio.board.log).size();
        radio.run(1);
        const Log log = withoutRamp(radio.board.log);
        const int calls = radioCalls(log, before);
        EXPECT_LE(calls, 1);
        if (log.size() > before + 1) {
            EXPECT_EQ(calls, 0);
        }
    }
}

/// A radio with the DAB station saved, plugged in again.
// uses-cert: stamp GOLD CC3F-A393-DFD3-E0ED
void unplugged(Board& board)
{
    chooseDab(board);
    powerAgain(board);
    board.dsp.on = true;
}

// uses-cert: stamp GOLD C864-D80C-FC06-9C52
TEST(ResumeSteps, AColdDabTuneIsNotWaitedForAndThePlayComesLater)
{
    Board board;
    unplugged(board);
    board.tuner.script.slow = true;
    Radio radio(board);
    runWatched(radio, glue_test::kRoundsColdTune);
    EXPECT_EQ(radio.count(ensembleLine()), 1);
    EXPECT_EQ(radio.count(playLine()), 0);
    board.tuner.land();
    runWatched(radio, glue_test::kRoundsColdTune);
    EXPECT_EQ(radio.count(ensembleLine()), 1);
    EXPECT_EQ(radio.count(playLine()), 1);
    EXPECT_EQ(radio.side.jobs.resumeJob.stage(), svc::ResumeStage::Done);
}

// uses-cert: stamp GOLD 7585-52E8-2A26-C85F
TEST(ResumeSteps, AnEnsembleNeverReachedIsGivenUp)
{
    Board board;
    unplugged(board);
    board.tuner.script.slow = true;
    Radio radio(board);
    runWatched(radio, glue_test::kRoundsToGiveUp);
    EXPECT_EQ(radio.count(ensembleLine()), svc::kResumeTuneAttempts);
    EXPECT_EQ(radio.count(playLine()), 0);
    EXPECT_EQ(radio.side.jobs.resumeJob.stage(), svc::ResumeStage::Failed);
}

// uses-cert: stamp GOLD 8DEB-8C39-3B16-8661
TEST(ResumeSteps, AnUnavailableRadioIsGivenUp)
{
    Board board;
    unplugged(board);
    board.tuner.script.tuneFailure = api::PortFailure::Unavailable;
    Radio radio(board);
    runWatched(radio, glue_test::kRoundsToGiveUp);
    EXPECT_EQ(radio.count(ensembleLine()), svc::kResumeTuneAttempts);
    EXPECT_EQ(radio.side.jobs.resumeJob.stage(), svc::ResumeStage::Failed);
}

// uses-cert: stamp GOLD 57D5-3415-FB78-5F54
TEST(ResumeSteps, ARadioNotAttachedYetIsWaitedForWithoutLimit)
{
    Board board;
    unplugged(board);
    board.tuner.script.absent = true;
    Radio radio(board);
    radio.run(glue_test::kRoundsToGiveUp);
    EXPECT_EQ(radioCalls(board.log, 0), 0);
    EXPECT_EQ(radio.side.jobs.resumeJob.stage(), svc::ResumeStage::Station);
    board.tuner.script.absent = false;
    radio.run(glue_test::kManyRounds);
    EXPECT_EQ(radio.side.jobs.resumeJob.stage(), svc::ResumeStage::Done);
}

// uses-cert: stamp GOLD 9818-E30B-C605-BDD4
TEST(ResumeSteps, TheNextPowerOnTunesAgainAtOnce)
{
    Board board;
    board.dsp.on = true;
    Radio radio(board);
    radio.run(glue_test::kRoundsNotReady);
    api::TuneRequest tune{.band = api::TunerBand::Fm};
    tune.frequencyKhz = glue_test::kFmKhz;
    ASSERT_TRUE(radio.ports.tuner.tune(tune));
    radio.run(glue_test::kManyRounds);
    for (int cycle = 0; cycle < 2; ++cycle) {
        powerAgain(board);
        radio.run(1);
        board.dsp.on = true;
        radio.run(glue_test::kRoundsNotReady);
        EXPECT_EQ(radio.count("tune fm " +
                              std::to_string(glue_test::kFmKhz)), 1);
    }
}

}  // namespace
