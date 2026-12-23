// uses-cert: stamp-file GOLD E707-693D-6BC4-F9D5
/// @file
/// Tests of the restore at every switch-on of the analog supply.

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

#include "fake_key_value_store.hpp"
#include "fake_resume_board.hpp"
#include "playback_test_constants.hpp"
#include "svc/playback_constants.hpp"
#include "svc/playback_memory.hpp"
#include "svc/playback_resume.hpp"
#include "svc/station_constants.hpp"

namespace {

using Log = std::vector<std::string>;

/// The first retry after a failure at the start.
constexpr auto kRetry = svc_test::kBoot + svc::kResumeRetry;

/// A memory, a board and the restore over them.
// uses-cert: stamp GOLD C77A-23FD-C029-8AD6
struct Rig {
    station_test::FakeKeyValueStore store;
    svc::PlaybackMemory memory{store};
    svc_test::FakeResumeBoard board;
    svc::ResumeRamp ramp{board};
    svc::PlaybackResume resume{{memory, board, board, board, board, ramp}};
};

/// The listener chose this volume on FM, with a station.
// uses-cert: stamp GOLD A3A2-4569-110B-71B6
void choose(Rig& rig, core::VolumeLevel volumeDb)
{
    EXPECT_TRUE(
        rig.memory.chooseStation(svc_test::kStationKhz, svc_test::kBoot));
    EXPECT_TRUE(rig.memory.chooseVolume(volumeDb, svc_test::kBoot));
}

// uses-cert: stamp GOLD 4E32-FBCB-17C9-B47F
std::string volumeCall(core::VolumeLevel volumeDb)
{
    const auto db = core::truncateTo<core::dB>(volumeDb.value());
    return "volume " + std::to_string(db.value());
}

// uses-cert: stamp GOLD ACCF-4C05-5BDD-49FD
std::string selectCall(svc::AudioSource source)
{
    return "select " + std::to_string(static_cast<int>(source));
}

// uses-cert: stamp GOLD 227A-AC60-A240-B299
std::string tuneCall()
{
    return "tune " + std::to_string(svc_test::kStationKhz.value());
}

/// The tune of a radio with no station: the bottom of FM.
// uses-cert: stamp GOLD A13D-C766-202D-169B
std::string bottomTuneCall()
{
    return "tune " + std::to_string(svc::kFmMin.value());
}

/// The calls of a whole restore on FM at that volume.
// uses-cert: stamp GOLD 1BE9-A084-46F0-14AC
Log restoreAt(core::VolumeLevel volumeDb)
{
    return {volumeCall(volumeDb), "sync", selectCall(svc::AudioSource::Fm),
            tuneCall()};
}

/// Expects the step to fail at that point.
// uses-cert: stamp GOLD 58DC-9F31-FAD5-1A89
void expectFailure(Rig& rig, core::Instant<core::ms> nowMs,
                   svc::ResumeError error) {
    const auto stepped = rig.resume.step(nowMs);
    ASSERT_FALSE(stepped.has_value());
    EXPECT_EQ(stepped.error(), error);
}

// uses-cert: stamp GOLD 5368-7F4E-8553-200F
TEST(PlaybackResume, WaitsForTheAnalogSupplyAndCallsNothing)
{
    Rig rig;
    rig.board.script().analogOn = false;
    EXPECT_TRUE(rig.resume.step(svc_test::kBoot));
    EXPECT_EQ(rig.resume.stage(), svc::ResumeStage::WaitingAnalog);
    EXPECT_EQ(rig.board.script().log, Log{});
}

// uses-cert: stamp GOLD 6F36-63BE-0AA5-554C
TEST(PlaybackResume, AppliesTheVolumeBeforeTheSourceThenTunes)
{
    Rig rig;
    choose(rig, svc_test::kQuietVolumeDb);
    EXPECT_TRUE(rig.resume.step(svc_test::kBoot));
    EXPECT_EQ(rig.resume.stage(), svc::ResumeStage::Done);
    EXPECT_EQ(rig.board.script().log, restoreAt(svc_test::kQuietVolumeDb));
    EXPECT_TRUE(rig.resume.step(kRetry));
    EXPECT_EQ(rig.board.script().log, restoreAt(svc_test::kQuietVolumeDb));
}

// uses-cert: stamp GOLD B938-7721-F36D-07B9
TEST(PlaybackResume, ALoudChoiceStartsAtTheStartUpVolume)
{
    Rig rig;
    choose(rig, svc_test::kLoudVolumeDb);
    EXPECT_TRUE(rig.resume.step(svc_test::kBoot));
    EXPECT_EQ(rig.board.script().log, restoreAt(svc::kStartupVolumeMax));
    EXPECT_EQ(rig.memory.current().volume(), svc_test::kLoudVolumeDb);
}

// uses-cert: stamp GOLD 4D18-5BD4-E61D-BC0C
TEST(PlaybackResume, WithoutAStationTheBottomOfFmIsTuned)
{
    Rig rig;
    EXPECT_TRUE(rig.resume.step(svc_test::kBoot));
    EXPECT_EQ(rig.resume.stage(), svc::ResumeStage::Done);
    EXPECT_EQ(rig.board.script().log,
              (Log{volumeCall(svc::kDefaultVolume), "sync",
                   selectCall(svc::AudioSource::Fm), bottomTuneCall()}));
}

// uses-cert: stamp GOLD F8F3-B408-40D2-6C83
TEST(PlaybackResume, NoSourceUntilTheVolumeIsAppliedAndRetriesWait)
{
    Rig rig;
    rig.board.script().volumeFailure = svc::VolumeError::NotReady;
    expectFailure(rig, svc_test::kBoot, svc::ResumeError::Volume);
    EXPECT_TRUE(rig.resume.step(kRetry - svc_test::kOneMs));
    const Log once{volumeCall(svc::kDefaultVolume), bottomTuneCall()};
    EXPECT_EQ(rig.board.script().log, once);
    expectFailure(rig, kRetry, svc::ResumeError::Volume);
    EXPECT_EQ(rig.board.script().log,
              (Log{once.front(), once.back(), once.front()}));
    EXPECT_EQ(rig.resume.stage(), svc::ResumeStage::Source);
}

// uses-cert: stamp GOLD DDDB-658B-9814-C21B
TEST(PlaybackResume, ADspNotReadyStillTunesTheStationOnce)
{
    Rig rig;
    choose(rig, svc_test::kQuietVolumeDb);
    rig.board.script().volumeFailure = svc::VolumeError::NotReady;
    expectFailure(rig, svc_test::kBoot, svc::ResumeError::Volume);
    const Log ahead{volumeCall(svc_test::kQuietVolumeDb), tuneCall()};
    EXPECT_EQ(rig.board.script().log, ahead);
    expectFailure(rig, kRetry, svc::ResumeError::Volume);
    EXPECT_EQ(rig.board.script().log,
              (Log{ahead[0], ahead[1], ahead[0]}));
    EXPECT_EQ(rig.resume.stage(), svc::ResumeStage::Source);
}

// uses-cert: stamp GOLD A49E-FDDE-9476-69F1
TEST(PlaybackResume, ARefusedTuneAheadNeverGivesTheSourceUp)
{
    Rig rig;
    choose(rig, svc_test::kQuietVolumeDb);
    rig.board.script().volumeFailure = svc::VolumeError::NotReady;
    rig.board.script().tuneFailure = svc::TuneError::Rejected;
    auto atMs = svc_test::kBoot;
    for (int round = 0; round <= svc::kResumeTuneAttempts; ++round) {
        expectFailure(rig, atMs, svc::ResumeError::Volume);
        atMs = atMs + svc::kResumeRetry;
    }
    EXPECT_EQ(rig.resume.stage(), svc::ResumeStage::Source);
}

// uses-cert: stamp GOLD 29EF-BB66-E054-C8DB
TEST(PlaybackResume, ANewSwitchOnTunesAheadAgain)
{
    Rig rig;
    choose(rig, svc_test::kQuietVolumeDb);
    rig.board.script().volumeFailure = svc::VolumeError::NotReady;
    expectFailure(rig, svc_test::kBoot, svc::ResumeError::Volume);
    rig.board.script().analogOn = false;
    EXPECT_TRUE(rig.resume.step(kRetry));
    rig.board.script().analogOn = true;
    rig.board.script().epoch = rig.board.script().epoch.next();
    expectFailure(rig, kRetry + svc::kResumeRetry, svc::ResumeError::Volume);
    const auto& log = rig.board.script().log;
    EXPECT_EQ(std::ranges::count(log, tuneCall()), 2);
}

// uses-cert: stamp GOLD CC2B-C071-54DB-8690
TEST(PlaybackResume, AFailedSyncSelectsNothing)
{
    Rig rig;
    rig.board.script().syncFailure = svc::SourceResumeError::Failed;
    expectFailure(rig, svc_test::kBoot, svc::ResumeError::Source);
    EXPECT_EQ(rig.board.script().log,
              (Log{volumeCall(svc::kDefaultVolume), "sync",
                   bottomTuneCall()}));
}

// uses-cert: stamp GOLD D999-93A7-661F-012B
TEST(PlaybackResume, AFailedSelectionIsNotReplacedByTheLastRadio)
{
    Rig rig;
    rig.board.script().chosenFailure = svc::SourceResumeError::Failed;
    expectFailure(rig, svc_test::kBoot, svc::ResumeError::Source);
    EXPECT_EQ(rig.board.script().log,
              (Log{volumeCall(svc::kDefaultVolume), "sync",
                   selectCall(svc::AudioSource::Fm), bottomTuneCall()}));
}

// uses-cert: stamp GOLD D779-C72F-58E8-147D
TEST(PlaybackResume, AnUnavailableSourceGivesTheLastRadio)
{
    Rig rig;
    EXPECT_TRUE(
        rig.memory.chooseSource(svc::AudioSource::Bluetooth, svc_test::kBoot));
    rig.board.script().chosenFailure = svc::SourceResumeError::Unavailable;
    EXPECT_TRUE(rig.resume.step(svc_test::kBoot));
    EXPECT_EQ(rig.board.script().log,
              (Log{volumeCall(svc::kDefaultVolume), "sync",
                   selectCall(svc::AudioSource::Bluetooth),
                   selectCall(svc::AudioSource::Dab), bottomTuneCall()}));
}

// uses-cert: stamp GOLD 350C-27DE-C123-E2BD
TEST(PlaybackResume, AFailedTuneRetriesOnlyTheStation)
{
    Rig rig;
    choose(rig, svc_test::kQuietVolumeDb);
    rig.board.script().tuneFailure = svc::TuneError::NotReady;
    expectFailure(rig, svc_test::kNearWrapMs, svc::ResumeError::Tune);
    EXPECT_EQ(rig.resume.stage(), svc::ResumeStage::Station);
    rig.board.script().tuneFailure.reset();
    rig.board.script().log.clear();
    EXPECT_TRUE(rig.resume.step(svc_test::kNearWrapMs + svc::kResumeRetry));
    EXPECT_EQ(rig.board.script().log, Log{tuneCall()});
    EXPECT_EQ(rig.resume.stage(), svc::ResumeStage::Done);
}

// uses-cert: stamp GOLD 3B92-680E-B466-0B38
TEST(PlaybackResume, ANewSwitchOnRepeatsEverything)
{
    Rig rig;
    choose(rig, svc_test::kQuietVolumeDb);
    EXPECT_TRUE(rig.resume.step(svc_test::kBoot));
    rig.board.script().log.clear();
    rig.board.script().epoch = rig.board.script().epoch.next();
    EXPECT_TRUE(rig.resume.step(svc_test::kBoot + svc_test::kOneMs));
    EXPECT_EQ(rig.board.script().log, restoreAt(svc_test::kQuietVolumeDb));
    rig.board.script().analogOn = false;
    EXPECT_TRUE(rig.resume.step(svc_test::kBoot + svc_test::kOneMs));
    rig.board.script().analogOn = true;
    rig.board.script().log.clear();
    EXPECT_TRUE(rig.resume.step(svc_test::kBoot + svc_test::kOneMs));
    EXPECT_EQ(rig.board.script().log, restoreAt(svc_test::kQuietVolumeDb));
}

// uses-cert: stamp GOLD 7DDF-B283-39D7-AC79
TEST(PlaybackResume, AChoiceMadeWhileWaitingWins)
{
    Rig rig;
    choose(rig, svc_test::kQuietVolumeDb);
    rig.board.script().volumeFailure = svc::VolumeError::NotReady;
    expectFailure(rig, svc_test::kBoot, svc::ResumeError::Volume);
    rig.board.script().volumeFailure.reset();
    rig.board.script().log.clear();
    choose(rig, svc_test::kOtherVolumeDb);
    EXPECT_TRUE(rig.resume.step(kRetry));
    EXPECT_EQ(rig.board.script().log, restoreAt(svc_test::kOtherVolumeDb));
}

/// Steps the restore at every retry instant, well past the last try.
// uses-cert: stamp GOLD B1D2-3440-C9BC-E3C6
int tunesAfterManyRounds(Rig& rig)
{
    auto now = svc_test::kBoot;
    for (int round = 0; round < svc_test::kManyRounds; ++round) {
        static_cast<void>(rig.resume.step(now));
        now = now + svc::kResumeRetry;
    }
    const Log& log = rig.board.script().log;
    return static_cast<int>(std::ranges::count(log, tuneCall()));
}

// uses-cert: stamp GOLD DDB0-147D-4748-0D45
TEST(PlaybackResume, ARefusedStationIsGivenUp)
{
    Rig rig;
    choose(rig, svc_test::kQuietVolumeDb);
    rig.board.script().tuneFailure = svc::TuneError::Rejected;
    EXPECT_EQ(tunesAfterManyRounds(rig), svc::kResumeTuneAttempts);
    EXPECT_EQ(rig.resume.stage(), svc::ResumeStage::Failed);
}

// uses-cert: stamp GOLD 0B8B-9346-A111-83D6
TEST(PlaybackResume, ATunerThatNeverAnswersIsGivenUp)
{
    Rig rig;
    choose(rig, svc_test::kQuietVolumeDb);
    rig.board.script().tuneFailure = svc::TuneError::Timeout;
    EXPECT_EQ(tunesAfterManyRounds(rig), svc::kResumeTuneAttempts);
    EXPECT_EQ(rig.resume.stage(), svc::ResumeStage::Failed);
}

// uses-cert: stamp GOLD AFEA-E97F-F873-EDFB
TEST(PlaybackResume, ATunerNotReadyYetIsWaitedFor)
{
    Rig rig;
    choose(rig, svc_test::kQuietVolumeDb);
    rig.board.script().tuneFailure = svc::TuneError::NotReady;
    EXPECT_EQ(tunesAfterManyRounds(rig), svc_test::kManyRounds);
    EXPECT_EQ(rig.resume.stage(), svc::ResumeStage::Station);
}

// uses-cert: stamp GOLD 2B8A-E31E-210A-3249
TEST(PlaybackResume, ANewSwitchOnTriesAGivenUpStationAgain)
{
    Rig rig;
    choose(rig, svc_test::kQuietVolumeDb);
    rig.board.script().tuneFailure = svc::TuneError::Rejected;
    EXPECT_EQ(tunesAfterManyRounds(rig), svc::kResumeTuneAttempts);
    rig.board.script().epoch = rig.board.script().epoch.next();
    rig.board.script().log.clear();
    EXPECT_EQ(tunesAfterManyRounds(rig), svc::kResumeTuneAttempts);
}

}  // namespace
