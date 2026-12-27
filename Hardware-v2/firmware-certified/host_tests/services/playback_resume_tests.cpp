// uses-cert: stamp-file GOLD EB42-3C61-2F9D-E785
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
// uses-cert: stamp GOLD 92C9-5A1A-B553-2ACF
struct Rig {
    station_test::FakeKeyValueStore store;
    svc::PlaybackMemory memory{store};
    svc_test::FakeResumeBoard board;
    svc::ResumeRamp ramp{board};
    svc::PlaybackResume resume{{memory, board, board, board, board, ramp}};
};

/// The listener chose this volume on FM, with a station.
// uses-cert: stamp GOLD FA9F-A18A-E050-9064
void choose(Rig& rig, core::VolumeLevel volumeDb)
{
    EXPECT_TRUE(
        rig.memory.chooseStation(svc_test::kStationKhz, svc_test::kBoot));
    EXPECT_TRUE(rig.memory.chooseVolume(volumeDb, svc_test::kBoot));
}

// uses-cert: stamp GOLD 57CC-F3A1-E7BA-DA5B
std::string volumeCall(core::VolumeLevel volumeDb)
{
    const auto db = core::truncateTo<core::dB>(volumeDb.value());
    return "volume " + std::to_string(db.value());
}

// uses-cert: stamp GOLD 27D8-9A83-0B63-211E
std::string selectCall(svc::AudioSource source)
{
    return "select " + std::to_string(static_cast<int>(source));
}

// uses-cert: stamp GOLD 8EA3-D92D-9105-E752
std::string tuneCall()
{
    return "tune " + std::to_string(svc_test::kStationKhz.value());
}

/// The tune of a radio with no station: the bottom of FM.
// uses-cert: stamp GOLD 8F76-EE0D-914E-4C52
std::string bottomTuneCall()
{
    return "tune " + std::to_string(svc::kFmMin.value());
}

/// The calls of a whole restore on FM at that volume.
// uses-cert: stamp GOLD 3A5A-F6EB-1A99-9AAE
Log restoreAt(core::VolumeLevel volumeDb)
{
    return {volumeCall(volumeDb), selectCall(svc::AudioSource::Fm), "sync",
            tuneCall()};
}

/// Expects the step to fail at that point.
// uses-cert: stamp GOLD 8AD3-2038-0021-4D70
void expectFailure(Rig& rig, core::Instant<core::ms> nowMs,
                   svc::ResumeError error) {
    const auto stepped = rig.resume.step(nowMs);
    ASSERT_FALSE(stepped.has_value());
    EXPECT_EQ(stepped.error(), error);
}

// uses-cert: stamp GOLD 7511-9CEC-8FCC-1524
TEST(PlaybackResume, WaitsForTheAnalogSupplyAndCallsNothing)
{
    Rig rig;
    rig.board.script().analogOn = false;
    EXPECT_TRUE(rig.resume.step(svc_test::kBoot));
    EXPECT_EQ(rig.resume.stage(), svc::ResumeStage::WaitingAnalog);
    EXPECT_EQ(rig.board.script().log, Log{});
}

// uses-cert: stamp GOLD 905B-04E2-EF1B-BD1A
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

// uses-cert: stamp GOLD B218-0398-3A93-2A8F
TEST(PlaybackResume, ALoudChoiceStartsAtTheStartUpVolume)
{
    Rig rig;
    choose(rig, svc_test::kLoudVolumeDb);
    EXPECT_TRUE(rig.resume.step(svc_test::kBoot));
    EXPECT_EQ(rig.board.script().log, restoreAt(svc::kStartupVolumeMax));
    EXPECT_EQ(rig.memory.current().volume(), svc_test::kLoudVolumeDb);
}

// uses-cert: stamp GOLD B0C0-F20C-3144-BD11
TEST(PlaybackResume, WithoutAStationTheBottomOfFmIsTuned)
{
    Rig rig;
    EXPECT_TRUE(rig.resume.step(svc_test::kBoot));
    EXPECT_EQ(rig.resume.stage(), svc::ResumeStage::Done);
    EXPECT_EQ(rig.board.script().log,
              (Log{volumeCall(svc::kDefaultVolume),
                   selectCall(svc::AudioSource::Fm),
                   "sync", bottomTuneCall()}));
}

// uses-cert: stamp GOLD E75E-00E2-A9D9-2BF5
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

// uses-cert: stamp GOLD 2C93-76E9-1884-7B14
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

// uses-cert: stamp GOLD AC46-23BF-E418-C003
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

// uses-cert: stamp GOLD 7372-17F4-3D44-BB89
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

/// The saved source is selected before the sync, which would open the radio.
// uses-cert: stamp GOLD 58A6-D95A-ABC5-7CDF
TEST(PlaybackResume, AFailedSyncFailsTheSourceAfterTheSelection)
{
    Rig rig;
    rig.board.script().syncFailure = svc::SourceResumeError::Failed;
    expectFailure(rig, svc_test::kBoot, svc::ResumeError::Source);
    EXPECT_EQ(rig.board.script().log,
              (Log{volumeCall(svc::kDefaultVolume),
                   selectCall(svc::AudioSource::Fm), "sync",
                   bottomTuneCall()}));
}

// uses-cert: stamp GOLD 70C4-109D-DEC4-D816
TEST(PlaybackResume, AFailedSelectionIsNotReplacedByTheLastRadio)
{
    Rig rig;
    rig.board.script().chosenFailure = svc::SourceResumeError::Failed;
    expectFailure(rig, svc_test::kBoot, svc::ResumeError::Source);
    EXPECT_EQ(rig.board.script().log,
              (Log{volumeCall(svc::kDefaultVolume),
                   selectCall(svc::AudioSource::Fm), bottomTuneCall()}));
}

// uses-cert: stamp GOLD 78DB-4107-E84C-9AF0
TEST(PlaybackResume, AnUnavailableSourceGivesTheLastRadio)
{
    Rig rig;
    EXPECT_TRUE(
        rig.memory.chooseSource(svc::AudioSource::Bluetooth, svc_test::kBoot));
    rig.board.script().chosenFailure = svc::SourceResumeError::Unavailable;
    EXPECT_TRUE(rig.resume.step(svc_test::kBoot));
    EXPECT_EQ(rig.board.script().log,
              (Log{volumeCall(svc::kDefaultVolume),
                   selectCall(svc::AudioSource::Bluetooth),
                   selectCall(svc::AudioSource::Dab), "sync",
                   bottomTuneCall()}));
}

// uses-cert: stamp GOLD EC31-4A95-9417-ED02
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

// uses-cert: stamp GOLD 700F-1577-72A0-80A3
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

// uses-cert: stamp GOLD 0292-0CAA-FC33-BDB9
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
// uses-cert: stamp GOLD A05C-C428-738E-E69E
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

// uses-cert: stamp GOLD D4D7-53EA-BB99-F64F
TEST(PlaybackResume, ARefusedStationIsGivenUp)
{
    Rig rig;
    choose(rig, svc_test::kQuietVolumeDb);
    rig.board.script().tuneFailure = svc::TuneError::Rejected;
    EXPECT_EQ(tunesAfterManyRounds(rig), svc::kResumeTuneAttempts);
    EXPECT_EQ(rig.resume.stage(), svc::ResumeStage::Failed);
}

// uses-cert: stamp GOLD 0CF5-8BD2-F72C-2640
TEST(PlaybackResume, ATunerThatNeverAnswersIsGivenUp)
{
    Rig rig;
    choose(rig, svc_test::kQuietVolumeDb);
    rig.board.script().tuneFailure = svc::TuneError::Timeout;
    EXPECT_EQ(tunesAfterManyRounds(rig), svc::kResumeTuneAttempts);
    EXPECT_EQ(rig.resume.stage(), svc::ResumeStage::Failed);
}

// uses-cert: stamp GOLD 47A6-2D92-CCF1-A5D1
TEST(PlaybackResume, ATunerNotReadyYetIsWaitedFor)
{
    Rig rig;
    choose(rig, svc_test::kQuietVolumeDb);
    rig.board.script().tuneFailure = svc::TuneError::NotReady;
    EXPECT_EQ(tunesAfterManyRounds(rig), svc_test::kManyRounds);
    EXPECT_EQ(rig.resume.stage(), svc::ResumeStage::Station);
}

// uses-cert: stamp GOLD 0A26-FC85-3463-055A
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

/// A power-up an alarm caused: the alarm plays its own source and station,
/// so only the start-up volume is written, which the selector waits for
/// (condition 11 of sveglie-timer-ora.md, addition of 27/12).
// uses-cert: stamp GOLD 9245-9E6B-864D-4C5F
TEST(PlaybackResume, AnAlarmPowerUpOnlyTakesTheStartUpVolume)
{
    Rig rig;
    choose(rig, svc_test::kQuietVolumeDb);
    rig.board.script().epoch =
        core::PowerEpoch::first().next(core::PoweredBy::Alarm);

    EXPECT_TRUE(rig.resume.step(svc_test::kBoot));

    EXPECT_EQ(rig.resume.stage(), svc::ResumeStage::Done);
    EXPECT_EQ(rig.board.script().log,
              Log{volumeCall(svc_test::kQuietVolumeDb)});
}

/// A failed start-up volume after an alarm power-up is tried again, and
/// still nothing else is asked.
// uses-cert: stamp GOLD F17D-D7EA-27B6-C4F6
TEST(PlaybackResume, AnAlarmPowerUpRetriesOnlyTheVolume)
{
    Rig rig;
    choose(rig, svc_test::kQuietVolumeDb);
    rig.board.script().epoch =
        core::PowerEpoch::first().next(core::PoweredBy::Alarm);
    rig.board.script().volumeFailure = svc::VolumeError::Failed;
    expectFailure(rig, svc_test::kBoot, svc::ResumeError::Volume);
    rig.board.script().volumeFailure.reset();

    EXPECT_TRUE(rig.resume.step(kRetry));

    EXPECT_EQ(rig.resume.stage(), svc::ResumeStage::Done);
    EXPECT_EQ(rig.board.script().log,
              (Log{volumeCall(svc_test::kQuietVolumeDb),
                   volumeCall(svc_test::kQuietVolumeDb)}));
}

/// A person powering the radio right after an alarm did gets the whole
/// restore.
// uses-cert: stamp GOLD E989-A054-D768-087B
TEST(PlaybackResume, APersonPowerUpRightAfterAnAlarmOneResumes)
{
    Rig rig;
    choose(rig, svc_test::kQuietVolumeDb);
    rig.board.script().epoch =
        core::PowerEpoch::first().next(core::PoweredBy::Alarm);
    EXPECT_TRUE(rig.resume.step(svc_test::kBoot));
    rig.board.script().log.clear();
    rig.board.script().epoch = rig.board.script().epoch.next();

    EXPECT_TRUE(rig.resume.step(svc_test::kBoot + svc_test::kOneMs));

    EXPECT_EQ(rig.resume.stage(), svc::ResumeStage::Done);
    EXPECT_EQ(rig.board.script().log, restoreAt(svc_test::kQuietVolumeDb));
}
