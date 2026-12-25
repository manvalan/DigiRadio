// uses-cert: stamp-file GOLD 4796-FB6D-19A6-E447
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
// uses-cert: stamp GOLD F9C1-466B-824D-D3E7
void ask(Radio& radio, double db)
{
    api::AudioProfileView profile{};
    profile.master = {db, db};
    ASSERT_TRUE(radio.ports.audio.apply(profile));
}

/// A radio that saved that volume, plugged in again.
// uses-cert: stamp GOLD F899-03EC-E703-7B32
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
// uses-cert: stamp GOLD 50E5-2CBB-EEB2-159D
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
// uses-cert: stamp GOLD 4F91-7617-44CB-2499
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
// uses-cert: stamp GOLD C302-7DDE-3EC4-0003
core::VolumeLevel saved(const Radio& radio)
{
    return radio.side.library.playback.current().volume();
}

// uses-cert: stamp GOLD F239-FADC-43F7-BCDA
TEST(ResumeRampGlue, ClimbsOneDecibelARoundToTheSavedVolume)
{
    Board board;
    unpluggedAt(board, glue_test::kModerateDb);
    Radio radio(board);
    radio.run(glue_test::kRampRounds);
    EXPECT_EQ(volumes(board.log), climbTo(glue_test::kModerateTenths));
    EXPECT_EQ(saved(radio).value().value(), glue_test::kModerateTenths);
}

// uses-cert: stamp GOLD 7245-0B4B-A53D-13AD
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
// uses-cert: stamp GOLD 5DD9-F0C8-F244-29E2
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

// uses-cert: stamp GOLD 9D19-422E-24AC-E60D
TEST(ResumeRampGlue, AVolumeOfTheUserStopsTheClimbAndStays)
{
    expectStoppedBy(glue_test::kQuietDb);
}

/// The slider at the bottom is the mute of the app.
// uses-cert: stamp GOLD 0DC5-B568-D645-A4AE
TEST(ResumeRampGlue, AMuteOfTheUserStopsTheClimb)
{
    expectStoppedBy(glue_test::kMuteDb);
}

/// A profile sent back with the volume the chip shows, as for a change of
/// the equalizer, is no volume command.
// uses-cert: stamp GOLD 94FB-E7F9-080B-8B0D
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

// uses-cert: stamp GOLD DB97-CC67-1097-4443
TEST(ResumeRampGlue, AQuietSavedVolumeDoesNotClimb)
{
    Board board;
    unpluggedAt(board, glue_test::kQuietDb);
    Radio radio(board);
    radio.run(glue_test::kRampRounds);
    const int quiet = glue_test::kQuietLevel.value().value();
    EXPECT_EQ(volumes(board.log), (std::vector<int>{quiet, quiet}));
}

// uses-cert: stamp GOLD B26F-C8EE-374B-F9E6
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
// uses-cert: stamp GOLD B1EF-1A40-CF21-7FD7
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

// uses-cert: stamp GOLD 7AE4-9A6C-FC0D-4EEF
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
    // The change was made, without the program mute (v6).
    EXPECT_EQ(radio.count("route " + std::to_string(static_cast<int>(
                  svc::AudioSource::Beep))), 1);
    EXPECT_EQ(radio.count("mute"), 0);
    EXPECT_EQ(volumes(board.log), std::vector<int>{});
}

}  // namespace
