// uses-cert: stamp-file GOLD AAB8-F4E2-BC5D-ACE1
/// @file
/// The radio plugged in again resumes by itself the last station and volume.

#include <gtest/gtest.h>

#include <string>

#include "main_glue/main_glue_rig.hpp"
#include "svc/playback_constants.hpp"

namespace {

using glue_test::Board;
using glue_test::Log;
using glue_test::Radio;

/// The play of the DAB station of the tests.
// uses-cert: stamp GOLD 1B9D-EC29-0379-A0A7
std::string playLine()
{
    return "play " + std::to_string(glue_test::kService);
}

/// The tune of its ensemble.
// uses-cert: stamp GOLD CCAE-38F6-DAAD-1190
std::string ensembleLine()
{
    return "tune dab " + std::to_string(glue_test::kEnsemble);
}

/// The listener plays the DAB station at a loud volume, and the state is
/// written.
// uses-cert: stamp GOLD 8B61-CD9E-F401-E3AC
void chooseDab(Board& board)
{
    board.dsp.on = true;
    Radio radio(board);
    radio.run(glue_test::kRoundsNotReady);
    api::TuneRequest tune{.band = api::TunerBand::Dab};
    tune.freqIndex = glue_test::kEnsemble;
    ASSERT_TRUE(radio.ports.tuner.tune(tune));
    ASSERT_TRUE(radio.ports.tuner.play(
        {glue_test::kService, glue_test::kComponent}));
    api::AudioProfileView profile{};
    profile.master = {glue_test::kLoudDb, glue_test::kLoudDb};
    ASSERT_TRUE(radio.ports.audio.apply(profile));
    radio.run(glue_test::kManyRounds);
}

/// Unplugged and plugged in: supply off, radio cold, log empty.
// uses-cert: stamp GOLD 9B0F-4A8B-6D27-5298
void powerAgain(Board& board)
{
    board.dsp.on = false;
    board.tuner.script.now = {};
    board.log.clear();
}

// uses-cert: stamp GOLD A58E-14C1-3733-64E7
TEST(ResumeAfterPower, WaitsForSupplyDspAndTunerThenVolumeRouteStation)
{
    Board board;
    chooseDab(board);
    powerAgain(board);
    board.dsp.startingCalls = glue_test::kRoundsNotReady;
    board.tuner.script.startingCalls = glue_test::kRoundsNotReady;
    Radio radio(board);
    radio.run(glue_test::kRoundsBeforeAnalog);
    EXPECT_EQ(board.log, Log{});
    board.dsp.on = true;
    radio.run(glue_test::kManyRounds);
    const std::string route =
        "route " + std::to_string(static_cast<int>(svc::AudioSource::Dab));
    const std::string volume =
        "volume " + glue_test::levelText(glue_test::kCeiling);
    // The selector writes the due volume again before its first route.
    EXPECT_EQ(board.log,
              (Log{volume, "mute", volume, route, "unmute", ensembleLine(),
                   playLine()}));
    EXPECT_EQ(radio.side.jobs.resumeJob.stage(), svc::ResumeStage::Done);
}

// uses-cert: stamp GOLD 43B2-6FC7-3476-DD33
TEST(ResumeAfterPower, ADabStationNotFoundIsReportedAndLeftAlone)
{
    Board board;
    chooseDab(board);
    powerAgain(board);
    board.tuner.script.playFailure = api::PortFailure::NotFound;
    board.dsp.on = true;
    Radio radio(board);
    radio.run(glue_test::kManyRounds);
    EXPECT_EQ(radio.count(playLine()), svc::kResumeTuneAttempts);
    EXPECT_EQ(radio.count(ensembleLine()), 1);
    EXPECT_EQ(radio.count("unmute"), 1);
    EXPECT_EQ(radio.side.jobs.resumeJob.stage(), svc::ResumeStage::Failed);
    const auto report = radio.side.sections.playback.renderValue();
    ASSERT_TRUE(report);
    EXPECT_NE(std::string(report->text()).find(R"("resume":"failed")"),
              std::string::npos);
    board.log.clear();
    radio.run(glue_test::kManyRounds);
    EXPECT_EQ(board.log, Log{});
}

// uses-cert: stamp GOLD DA01-4E6B-D7FC-553D
TEST(ResumeAfterPower, AnFmChoiceAndAQuietVolumeComeBackAsTheyWere)
{
    Board board;
    board.dsp.on = true;
    {
        Radio radio(board);
        radio.run(glue_test::kRoundsNotReady);
        api::TuneRequest tune{.band = api::TunerBand::Fm};
        tune.frequencyKhz = glue_test::kFmKhz;
        ASSERT_TRUE(radio.ports.tuner.tune(tune));
        api::AudioProfileView profile{};
        profile.master = {glue_test::kQuietDb, glue_test::kQuietDb};
        ASSERT_TRUE(radio.ports.audio.apply(profile));
        radio.run(glue_test::kManyRounds);
    }
    powerAgain(board);
    board.dsp.on = true;
    Radio radio(board);
    radio.run(glue_test::kManyRounds);
    EXPECT_GT(radio.count("volume " +
                          glue_test::levelText(glue_test::kQuietLevel)), 0);
    EXPECT_EQ(radio.count("tune fm " +
                          std::to_string(glue_test::kFmKhz)), 1);
}

}  // namespace
