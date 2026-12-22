// uses-cert: stamp-file GOLD BF55-745A-0781-CEE3
/// @file
/// Tests of the restore at every switch-on of the analog supply.

#include <gtest/gtest.h>

#include <cstdint>
#include <string>
#include <vector>

#include "fake_key_value_store.hpp"
#include "fake_resume_board.hpp"
#include "playback_test_constants.hpp"
#include "svc/playback_constants.hpp"
#include "svc/playback_memory.hpp"
#include "svc/playback_resume.hpp"

namespace {

using Log = std::vector<std::string>;

/// A memory, a board and the restore over them.
// uses-cert: stamp GOLD B0F5-26C1-A5E9-EE04
struct Rig {
    station_test::FakeKeyValueStore store;
    svc::PlaybackMemory memory{store};
    svc_test::FakeResumeBoard board;
    svc::PlaybackResume resume{{memory, board, board, board, board}};
};

/// The listener chose this volume on FM, with a station.
// uses-cert: stamp GOLD 0626-3DD0-B86D-0FEB
void choose(Rig& rig, int volumeDb)
{
    EXPECT_TRUE(rig.memory.chooseStation(svc_test::kStationKhz, 0));
    EXPECT_TRUE(rig.memory.chooseVolume(volumeDb, 0));
}

// uses-cert: stamp GOLD 5F28-E0A5-4C31-A787
std::string volumeCall(int volumeDb)
{
    return "volume " + std::to_string(volumeDb);
}

// uses-cert: stamp GOLD ACCF-4C05-5BDD-49FD
std::string selectCall(svc::AudioSource source)
{
    return "select " + std::to_string(static_cast<int>(source));
}

// uses-cert: stamp GOLD 8880-C4A4-FCF0-32E7
std::string tuneCall()
{
    return "tune " + std::to_string(svc_test::kStationKhz);
}

/// The calls of a whole restore on FM at that volume.
// uses-cert: stamp GOLD 27D1-20DD-9784-EDE2
Log restoreAt(int volumeDb)
{
    return {volumeCall(volumeDb), "sync", selectCall(svc::AudioSource::Fm),
            tuneCall()};
}

/// Expects the step to fail at that point.
// uses-cert: stamp GOLD 57CF-A530-AC2B-5453
void expectFailure(Rig& rig, std::uint32_t nowMs, svc::ResumeError error)
{
    const auto stepped = rig.resume.step(nowMs);
    ASSERT_FALSE(stepped.has_value());
    EXPECT_EQ(stepped.error(), error);
}

// uses-cert: stamp GOLD 0D2A-9562-EAEB-8511
TEST(PlaybackResume, WaitsForTheAnalogSupplyAndCallsNothing)
{
    Rig rig;
    rig.board.script().analogOn = false;
    EXPECT_TRUE(rig.resume.step(0));
    EXPECT_EQ(rig.resume.stage(), svc::ResumeStage::WaitingAnalog);
    EXPECT_EQ(rig.board.script().log, Log{});
}

// uses-cert: stamp GOLD BD60-0487-7763-FAA9
TEST(PlaybackResume, AppliesTheVolumeBeforeTheSourceThenTunes)
{
    Rig rig;
    choose(rig, svc_test::kQuietVolumeDb);
    EXPECT_TRUE(rig.resume.step(0));
    EXPECT_EQ(rig.resume.stage(), svc::ResumeStage::Done);
    EXPECT_EQ(rig.board.script().log, restoreAt(svc_test::kQuietVolumeDb));
    EXPECT_TRUE(rig.resume.step(svc::kResumeRetryMs));
    EXPECT_EQ(rig.board.script().log, restoreAt(svc_test::kQuietVolumeDb));
}

// uses-cert: stamp GOLD F868-8349-C027-9181
TEST(PlaybackResume, ALoudChoiceStartsAtTheStartUpVolume)
{
    Rig rig;
    choose(rig, svc_test::kLoudVolumeDb);
    EXPECT_TRUE(rig.resume.step(0));
    EXPECT_EQ(rig.board.script().log, restoreAt(svc::kStartupVolumeMaxDb));
    EXPECT_EQ(rig.memory.current().volumeDb(), svc_test::kLoudVolumeDb);
}

// uses-cert: stamp GOLD A99C-BF07-B0AC-15A5
TEST(PlaybackResume, WithoutAStationNothingIsTuned)
{
    Rig rig;
    EXPECT_TRUE(rig.resume.step(0));
    EXPECT_EQ(rig.resume.stage(), svc::ResumeStage::Done);
    EXPECT_EQ(rig.board.script().log,
              (Log{volumeCall(svc::kDefaultVolumeDb), "sync",
                   selectCall(svc::AudioSource::Fm)}));
}

// uses-cert: stamp GOLD 7A90-0A4A-B0A0-9410
TEST(PlaybackResume, NoSourceUntilTheVolumeIsAppliedAndRetriesWait)
{
    Rig rig;
    rig.board.script().volumeFailure = svc::VolumeError::NotReady;
    expectFailure(rig, 0, svc::ResumeError::Volume);
    EXPECT_TRUE(rig.resume.step(svc::kResumeRetryMs - 1));
    const Log once{volumeCall(svc::kDefaultVolumeDb)};
    EXPECT_EQ(rig.board.script().log, once);
    expectFailure(rig, svc::kResumeRetryMs, svc::ResumeError::Volume);
    EXPECT_EQ(rig.board.script().log,
              (Log{once.front(), once.front()}));
    EXPECT_EQ(rig.resume.stage(), svc::ResumeStage::Source);
}

// uses-cert: stamp GOLD 9850-2114-5D61-B0D1
TEST(PlaybackResume, AFailedSyncSelectsNothing)
{
    Rig rig;
    rig.board.script().syncFailure = svc::SourceResumeError::Failed;
    expectFailure(rig, 0, svc::ResumeError::Source);
    EXPECT_EQ(rig.board.script().log,
              (Log{volumeCall(svc::kDefaultVolumeDb), "sync"}));
}

// uses-cert: stamp GOLD B76D-820B-CF40-BEAD
TEST(PlaybackResume, AFailedSelectionIsNotReplacedByTheLastRadio)
{
    Rig rig;
    rig.board.script().chosenFailure = svc::SourceResumeError::Failed;
    expectFailure(rig, 0, svc::ResumeError::Source);
    EXPECT_EQ(rig.board.script().log,
              (Log{volumeCall(svc::kDefaultVolumeDb), "sync",
                   selectCall(svc::AudioSource::Fm)}));
}

// uses-cert: stamp GOLD 615F-BA33-6B6B-CA33
TEST(PlaybackResume, AnUnavailableSourceGivesTheLastRadio)
{
    Rig rig;
    EXPECT_TRUE(rig.memory.chooseSource(svc::AudioSource::Bluetooth, 0));
    rig.board.script().chosenFailure = svc::SourceResumeError::Unavailable;
    EXPECT_TRUE(rig.resume.step(0));
    EXPECT_EQ(rig.board.script().log,
              (Log{volumeCall(svc::kDefaultVolumeDb), "sync",
                   selectCall(svc::AudioSource::Bluetooth),
                   selectCall(svc::AudioSource::Dab)}));
}

// uses-cert: stamp GOLD E998-B655-46D6-49EE
TEST(PlaybackResume, AFailedTuneRetriesOnlyTheStation)
{
    Rig rig;
    choose(rig, svc_test::kQuietVolumeDb);
    rig.board.script().tuneFailure = svc::TuneError::NotReady;
    expectFailure(rig, svc_test::kNearWrapMs, svc::ResumeError::Tune);
    EXPECT_EQ(rig.resume.stage(), svc::ResumeStage::Station);
    rig.board.script().tuneFailure.reset();
    rig.board.script().log.clear();
    EXPECT_TRUE(rig.resume.step(svc_test::kNearWrapMs + svc::kResumeRetryMs));
    EXPECT_EQ(rig.board.script().log, Log{tuneCall()});
    EXPECT_EQ(rig.resume.stage(), svc::ResumeStage::Done);
}

// uses-cert: stamp GOLD 033B-5ABE-D28C-AB1B
TEST(PlaybackResume, ANewSwitchOnRepeatsEverything)
{
    Rig rig;
    choose(rig, svc_test::kQuietVolumeDb);
    EXPECT_TRUE(rig.resume.step(0));
    rig.board.script().log.clear();
    rig.board.script().cycles =
        rig.board.script().cycles.next();
    EXPECT_TRUE(rig.resume.step(1));
    EXPECT_EQ(rig.board.script().log, restoreAt(svc_test::kQuietVolumeDb));
    rig.board.script().analogOn = false;
    EXPECT_TRUE(rig.resume.step(1));
    rig.board.script().analogOn = true;
    rig.board.script().log.clear();
    EXPECT_TRUE(rig.resume.step(1));
    EXPECT_EQ(rig.board.script().log, restoreAt(svc_test::kQuietVolumeDb));
}

// uses-cert: stamp GOLD E55E-5C70-C5B4-4C01
TEST(PlaybackResume, AChoiceMadeWhileWaitingWins)
{
    Rig rig;
    choose(rig, svc_test::kQuietVolumeDb);
    rig.board.script().volumeFailure = svc::VolumeError::NotReady;
    expectFailure(rig, 0, svc::ResumeError::Volume);
    rig.board.script().volumeFailure.reset();
    rig.board.script().log.clear();
    choose(rig, svc_test::kOtherVolumeDb);
    EXPECT_TRUE(rig.resume.step(svc::kResumeRetryMs));
    EXPECT_EQ(rig.board.script().log, restoreAt(svc_test::kOtherVolumeDb));
}

}  // namespace
