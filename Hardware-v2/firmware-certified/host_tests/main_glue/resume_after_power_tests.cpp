// uses-cert: stamp-file GOLD 2C2C-5079-5C49-F41C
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
using glue_test::withoutRamp;

/// The last line of the log that is one of those two; empty if none is.
// uses-cert: stamp GOLD BEF1-98A4-A131-AF99
std::string lastOf(const Log& log, const std::string& one,
                   const std::string& other)
{
    for (auto at = log.rbegin(); at != log.rend(); ++at) {
        if (at->starts_with(one) || at->starts_with(other)) {
            return *at;
        }
    }
    return {};
}

/// The output is open, at the start-up volume.
// uses-cert: stamp GOLD E0D9-1800-2E7D-3410
void expectOpenAtTheCeiling(const Log& log)
{
    EXPECT_EQ(lastOf(log, "mute", "unmute"), "unmute");
    EXPECT_EQ(lastOf(withoutRamp(log), "volume ", "volume "),
              "volume " + glue_test::levelText(glue_test::kCeiling));
}

/// The listener tunes the FM station through the port of the routes, after
/// a restore that was given up.
// uses-cert: stamp GOLD 6C77-C8ED-6B3D-5C6C
void tuneFmAfterAFailedResume(Board& board)
{
    Radio radio(board);
    radio.run(glue_test::kManyRounds);
    ASSERT_EQ(radio.side.jobs.resumeJob.stage(), svc::ResumeStage::Failed);
    expectOpenAtTheCeiling(board.log);
    api::TuneRequest tune{.band = api::TunerBand::Fm};
    tune.frequencyKhz = glue_test::kFmKhz;
    ASSERT_TRUE(radio.ports.tuner.tune(tune));
    radio.run(glue_test::kManyRounds);
    EXPECT_EQ(radio.count("tune fm " + std::to_string(glue_test::kFmKhz)),
              1);
    expectOpenAtTheCeiling(board.log);
}

// uses-cert: stamp GOLD F247-3368-EE07-AC75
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
    EXPECT_EQ(withoutRamp(board.log),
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

/// The composition of Radio takes no Bluetooth port: the BT1058 has its own
/// task, and no speaker is there for the restore to wait for.
// uses-cert: stamp GOLD C8FE-5B38-E530-446D
TEST(ResumeAfterPower, ASpeakerThatConnectsLaterNeitherDelaysNorFailsTheResume)
{
    Board board;
    chooseDab(board);
    powerAgain(board);
    board.dsp.on = true;
    Radio radio(board);
    radio.run(glue_test::kManyRounds);
    const std::string route =
        "route " + std::to_string(static_cast<int>(svc::AudioSource::Dab));
    const std::string volume =
        "volume " + glue_test::levelText(glue_test::kCeiling);
    const Log restored{volume,   "mute",         volume,    route,
                       "unmute", ensembleLine(), playLine()};
    EXPECT_EQ(withoutRamp(board.log), restored);
    EXPECT_EQ(radio.side.jobs.resumeJob.stage(), svc::ResumeStage::Done);
    // However late the speaker comes, nothing is done again.
    radio.run(glue_test::kRoundsToGiveUp);
    EXPECT_EQ(withoutRamp(board.log), restored);
    EXPECT_EQ(radio.side.jobs.resumeJob.stage(), svc::ResumeStage::Done);
}

// uses-cert: stamp GOLD E9D3-9C57-346A-567D
TEST(ResumeAfterPower, AfterAFailedResumeTheSourceIsOpenAndTheUserCanTune)
{
    Board board;
    chooseDab(board);
    powerAgain(board);
    board.tuner.script.playFailure = api::PortFailure::NotFound;
    board.dsp.on = true;
    tuneFmAfterAFailedResume(board);
    powerAgain(board);
    board.dsp.on = true;
    Radio radio(board);
    radio.run(glue_test::kManyRounds);
    EXPECT_EQ(radio.count("tune fm " + std::to_string(glue_test::kFmKhz)),
              1);
    EXPECT_EQ(radio.count(ensembleLine()), 0);
    EXPECT_EQ(radio.side.jobs.resumeJob.stage(), svc::ResumeStage::Done);
}

}  // namespace
