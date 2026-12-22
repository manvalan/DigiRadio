// uses-cert: stamp-file GOLD DDCE-0470-90DC-DA2A
/// @file
/// The radio plugged in again resumes by itself the last station and volume.

#include <gtest/gtest.h>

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

// uses-cert: stamp GOLD 3808-AE5D-4273-5C3D
TEST(ResumeAfterPower, WaitsForSupplyDspAndTunerThenVolumeRouteStation)
{
    Board board;
    chooseDab(board);
    powerAgain(board);
    board.dsp.startingCalls = glue_test::kRoundsNotReady;
    board.tuner.script.absent = true;
    Radio radio(board);
    radio.run(glue_test::kRoundsBeforeAnalog);
    EXPECT_EQ(board.log, Log{});
    board.dsp.on = true;
    radio.run(glue_test::kRoundsNotReady);
    board.tuner.script.absent = false;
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
