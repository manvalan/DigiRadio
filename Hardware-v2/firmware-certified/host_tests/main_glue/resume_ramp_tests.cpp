// uses-cert: stamp-file GOLD 291E-2201-BEBF-1F40
/// @file
/// After an analog power-on the volume climbs from the start-up ceiling to
/// the saved one, no higher than the resume ceiling.

#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "main_glue/main_glue_rig.hpp"
#include "main_glue/ramp_constants.hpp"

namespace {

using glue_test::Board;
using glue_test::Log;
using glue_test::powerAgain;
using glue_test::Radio;

/// The profile route asks for that volume on both channels.
// uses-cert: stamp GOLD 3093-8DCF-49A9-3AC7
void ask(Radio& radio, double db)
{
    api::AudioProfileView profile{};
    profile.master = {db, db};
    ASSERT_TRUE(radio.ports.audio.apply(profile));
}

/// A radio that saved that volume, plugged in again.
// uses-cert: stamp GOLD 0B37-0F80-310F-1503
void unpluggedAt(Board& board, double db)
{
    board.dsp.on = true;
    {
        Radio radio(board);
        radio.run(glue_test::kRoundsNotReady);
        ask(radio, db);
        radio.run(glue_test::kManyRounds);
    }
    powerAgain(board);
    board.audio.now = {};
    board.dsp.on = true;
}

/// The volumes the DSP was given, in tenths of a dB.
// uses-cert: stamp GOLD 3D7B-59E1-A42A-C6BA
std::vector<int> volumes(const Log& log)
{
    const std::string prefix = "volume ";
    std::vector<int> found;
    for (const std::string& line : log) {
        if (line.starts_with(prefix)) {
            found.push_back(std::stoi(line.substr(prefix.size())));
        }
    }
    return found;
}

/// The start-up volume twice (restore and selector), then one step of 1 dB
/// after another up to the last level.
// uses-cert: stamp GOLD 3126-4ED9-DFD8-00F8
std::vector<int> climbTo(int last)
{
    std::vector<int> expected{glue_test::kStartTenths};
    for (int level = glue_test::kStartTenths; level <= last;
         level += glue_test::kStepTenths) {
        expected.push_back(level);
    }
    return expected;
}

/// The saved volume of the radio.
// uses-cert: stamp GOLD 3F61-B471-D18B-9BB8
core::VolumeLevel saved(const Radio& radio)
{
    return radio.side.library.playback.current().volume();
}

// uses-cert: stamp GOLD 9EC7-5EC0-96E1-415C
TEST(ResumeRampGlue, ClimbsOneDecibelARoundToTheSavedVolume)
{
    Board board;
    unpluggedAt(board, glue_test::kModerateDb);
    Radio radio(board);
    radio.run(glue_test::kRampRounds);
    EXPECT_EQ(volumes(board.log), climbTo(glue_test::kModerateTenths));
    EXPECT_EQ(saved(radio).value().value(), glue_test::kModerateTenths);
}

// uses-cert: stamp GOLD 2E1A-962B-4D69-85B2
TEST(ResumeRampGlue, AVeryLoudSavedVolumeStopsAtTheResumeCeiling)
{
    Board board;
    unpluggedAt(board, glue_test::kVeryLoudDb);
    Radio radio(board);
    radio.run(glue_test::kRampRounds);
    EXPECT_EQ(volumes(board.log), climbTo(glue_test::kResumeTenths));
    EXPECT_EQ(saved(radio).value().value(), glue_test::kVeryLoudTenths);
}

/// What the DSP is given after a command in the middle of the climb.
// uses-cert: stamp GOLD 641F-A3CA-0339-61AF
void expectStoppedBy(double db)
{
    Board board;
    unpluggedAt(board, glue_test::kModerateDb);
    Radio radio(board);
    radio.run(glue_test::kRoundsHalfway);
    ask(radio, db);
    board.log.clear();
    radio.run(glue_test::kRampRounds);
    EXPECT_EQ(volumes(board.log), std::vector<int>{});
}

// uses-cert: stamp GOLD FA41-6251-4E5A-0412
TEST(ResumeRampGlue, AVolumeOfTheUserStopsTheClimbAndStays)
{
    expectStoppedBy(glue_test::kQuietDb);
}

/// The slider at the bottom is the mute of the app.
// uses-cert: stamp GOLD E84E-A35F-A0A0-7A0F
TEST(ResumeRampGlue, AMuteOfTheUserStopsTheClimb)
{
    expectStoppedBy(glue_test::kMuteDb);
}

/// A profile sent back with the volume the chip shows, as for a change of
/// the equalizer, is no volume command.
// uses-cert: stamp GOLD 7FE5-7196-A1B1-27A9
TEST(ResumeRampGlue, AProfileThatKeepsTheVolumeNeitherStopsNorSaves)
{
    Board board;
    unpluggedAt(board, glue_test::kModerateDb);
    Radio radio(board);
    radio.run(glue_test::kRoundsHalfway);
    board.audio.now.master = {glue_test::kQuietDb, glue_test::kQuietDb};
    ask(radio, glue_test::kQuietDb);
    radio.run(glue_test::kRampRounds);
    EXPECT_EQ(volumes(board.log), climbTo(glue_test::kModerateTenths));
    EXPECT_EQ(saved(radio).value().value(), glue_test::kModerateTenths);
}

// uses-cert: stamp GOLD BF4F-8B62-EB23-28CB
TEST(ResumeRampGlue, AQuietSavedVolumeDoesNotClimb)
{
    Board board;
    unpluggedAt(board, glue_test::kQuietDb);
    Radio radio(board);
    radio.run(glue_test::kRampRounds);
    const int quiet = glue_test::kQuietLevel.value().value();
    EXPECT_EQ(volumes(board.log), (std::vector<int>{quiet, quiet}));
}

// uses-cert: stamp GOLD E81D-6D1D-4098-8BC5
TEST(ResumeRampGlue, AStepTheDspDoesNotTakeIsAskedAgain)
{
    Board board;
    unpluggedAt(board, glue_test::kModerateDb);
    Radio radio(board);
    radio.run(glue_test::kRoundsHalfway);
    board.dsp.startingCalls = glue_test::kRoundsNotReady;
    radio.run(glue_test::kRampRounds);
    EXPECT_EQ(volumes(board.log), climbTo(glue_test::kModerateTenths));
}

/// Off in the middle of the climb: nothing more; on again, from the start.
// uses-cert: stamp GOLD 0C5A-60B9-DFDE-5244
TEST(ResumeRampGlue, TheSupplyOffEndsTheClimbAndTheNextOneStartsOver)
{
    Board board;
    unpluggedAt(board, glue_test::kModerateDb);
    Radio radio(board);
    radio.run(glue_test::kRoundsHalfway);
    board.dsp.on = false;
    board.log.clear();
    radio.run(glue_test::kRampRounds);
    EXPECT_EQ(volumes(board.log), std::vector<int>{});
    board.dsp.on = true;
    radio.run(glue_test::kRampRounds);
    EXPECT_EQ(volumes(board.log).back(), glue_test::kModerateTenths);
    EXPECT_EQ(volumes(board.log).front(), glue_test::kStartTenths);
}

// uses-cert: stamp GOLD BABA-7A2E-C25A-E52B
TEST(ResumeRampGlue, AChangeOfSourceDoesNotClimbAgain)
{
    Board board;
    unpluggedAt(board, glue_test::kModerateDb);
    Radio radio(board);
    radio.run(glue_test::kRampRounds);
    board.log.clear();
    api::AudioProfileView profile{};
    profile.source = api::AudioSource::Beep;
    ASSERT_TRUE(radio.ports.audio.apply(profile));
    radio.run(glue_test::kRampRounds);
    EXPECT_EQ(radio.count("mute"), 1);
    EXPECT_EQ(volumes(board.log), std::vector<int>{});
}

}  // namespace
