// uses-cert: stamp-file GOLD 74E3-9E23-0D23-7576
/// @file
/// What the routes do is routed by the selector and recorded.

#include <gtest/gtest.h>

#include <string>

#include "main_glue/main_glue_rig.hpp"

namespace {

using glue_test::Board;
using glue_test::Radio;

/// A board with the supply on and the services past their restore.
// uses-cert: stamp GOLD 1B33-0E78-626F-C57B
struct Running {
    // uses-cert: stamp GOLD 213C-F8D1-4506-65F8
    Running()
    {
        board.dsp.on = true;
        radio.emplace(board);
        radio->run(glue_test::kRoundsNotReady);
        board.log.clear();
    }

    /// What is remembered.
    // uses-cert: stamp GOLD E443-5AD1-E675-A5E3
    svc::PlaybackState remembered() const
    {
        return radio->side.library.playback.current();
    }

    Board board;
    std::optional<Radio> radio;
};

/// A profile at the quiet volume with that source.
// uses-cert: stamp GOLD CDE5-61C7-82C1-FE8E
api::AudioProfileView quiet(api::AudioSource source)
{
    api::AudioProfileView profile{};
    profile.source = source;
    profile.master = {glue_test::kQuietDb, glue_test::kQuietDb};
    return profile;
}

// uses-cert: stamp GOLD 67CD-514F-8615-D5D5
TEST(ListenerPorts, ARefusedProfileRoutesAndRecordsNothing)
{
    Running run;
    const auto before = run.remembered();
    run.board.audio.failure = api::PortFailure::Rejected;
    EXPECT_FALSE(run.radio->ports.audio.apply(quiet(api::AudioSource::Beep)));
    EXPECT_EQ(run.board.log, glue_test::Log{});
    EXPECT_EQ(run.remembered(), before);
}

// uses-cert: stamp GOLD EF33-152D-702D-2B47
TEST(ListenerPorts, ASourceChangeGoesThroughTheSelector)
{
    Running run;
    EXPECT_TRUE(run.radio->ports.audio.apply(quiet(api::AudioSource::Beep)));
    const std::string route =
        "route " + std::to_string(static_cast<int>(svc::AudioSource::Beep));
    // No program mute around it: the DSP crosses the inputs (v6).
    EXPECT_EQ(run.board.log, (glue_test::Log{route}));
    // The DSP port was given its own source: only the selector moves it.
    EXPECT_EQ(run.board.audio.now.source, api::AudioSource::Radio);
    // A beep is not what the listener wants to find at the next power-on.
    EXPECT_EQ(run.remembered().source(), svc::AudioSource::Fm);
    EXPECT_EQ(run.remembered().volume(), glue_test::kQuietLevel);
}

// uses-cert: stamp GOLD FD71-C734-1A1F-CAA5
TEST(ListenerPorts, BluetoothIsNotASourceOfThisHardware)
{
    Running run;
    const auto applied =
        run.radio->ports.audio.apply(quiet(api::AudioSource::Bluetooth));
    ASSERT_FALSE(applied);
    EXPECT_EQ(applied.error(), api::PortFailure::Rejected);
    EXPECT_EQ(run.remembered().source(), svc::AudioSource::Fm);
}

// uses-cert: stamp GOLD 0E49-82AA-0406-6A80
TEST(ListenerPorts, APutWithTheShownSourceRoutesNothing)
{
    Running run;
    EXPECT_TRUE(run.radio->ports.audio.apply(quiet(api::AudioSource::Radio)));
    EXPECT_EQ(run.board.log, glue_test::Log{});
    EXPECT_EQ(run.board.audio.now.master.leftDb, glue_test::kQuietDb);
    EXPECT_EQ(run.remembered().volume(), glue_test::kQuietLevel);
}

// uses-cert: stamp GOLD 941C-08F4-31E2-37D4
TEST(ListenerPorts, ARefusedSourceStillLeavesTheVolumeApplied)
{
    Running run;
    EXPECT_FALSE(
        run.radio->ports.audio.apply(quiet(api::AudioSource::Bluetooth)));
    EXPECT_EQ(run.board.log, glue_test::Log{});
    EXPECT_EQ(run.board.audio.now.master.leftDb, glue_test::kQuietDb);
    EXPECT_EQ(run.remembered().volume(), glue_test::kQuietLevel);
}

/// A PUT with the source in force asks the selector nothing, so it is the
/// sync of the loop that reopens a mute left closed.
// uses-cert: stamp GOLD 8152-F4C6-213E-F9AF
TEST(ListenerPorts, TheSyncReopensAMuteLeftClosedThatASamePutLeaves)
{
    Running run;
    svc::IStandby& standby = run.radio->side.listening.selector;
    ASSERT_TRUE(standby.enter());
    run.board.dsp.unmuteFails = true;
    ASSERT_FALSE(standby.leave());
    run.board.dsp.unmuteFails = false;
    run.board.log.clear();

    ASSERT_TRUE(run.radio->ports.audio.apply(quiet(api::AudioSource::Radio)));
    EXPECT_EQ(run.radio->count("unmute"), 0);
    run.radio->run(1);

    EXPECT_EQ(run.radio->count("unmute"), 1);
}

/// A scene can leave the DSP on an input the selector refuses.
// uses-cert: stamp GOLD 4C14-9566-0030-EE01
TEST(ListenerPorts, AShownSourceTheSelectorRefusesTakesANewVolume)
{
    Running run;
    run.board.audio.now.source = api::AudioSource::Bluetooth;
    EXPECT_TRUE(
        run.radio->ports.audio.apply(quiet(api::AudioSource::Bluetooth)));
    EXPECT_EQ(run.board.log, glue_test::Log{});
    EXPECT_EQ(run.board.audio.now.master.leftDb, glue_test::kQuietDb);
    EXPECT_EQ(run.remembered().volume(), glue_test::kQuietLevel);
    EXPECT_EQ(run.remembered().source(), svc::AudioSource::Fm);
}

// uses-cert: stamp GOLD 5EAF-B4F9-581B-4A37
TEST(ListenerPorts, ADabProgrammeIsRecordedWithItsEnsembleAndSource)
{
    Running run;
    api::TuneRequest tune{.band = api::TunerBand::Dab};
    tune.freqIndex = glue_test::kEnsemble;
    ASSERT_TRUE(run.radio->ports.tuner.tune(tune));
    EXPECT_FALSE(run.remembered().lastStation());
    ASSERT_TRUE(run.radio->ports.tuner.play(
        {glue_test::kService, glue_test::kComponent}));
    const auto station = run.remembered().lastStation();
    ASSERT_TRUE(station);
    const auto& dab = std::get<svc::DabTarget>(*station);
    EXPECT_EQ(dab.channel.index().value(), glue_test::kEnsemble);
    EXPECT_EQ(dab.serviceId, glue_test::kService);
    EXPECT_EQ(run.remembered().source(), svc::AudioSource::Dab);
}

// uses-cert: stamp GOLD 0FDD-3B09-C4F8-EDD4
TEST(ListenerPorts, ASeekIsAChoiceAndAFailedTuneIsNot)
{
    Running run;
    run.board.tuner.script.tuneFailure = api::PortFailure::TuneFailed;
    api::TuneRequest tune{.band = api::TunerBand::Fm};
    tune.frequencyKhz = glue_test::kFmKhz;
    EXPECT_FALSE(run.radio->ports.tuner.tune(tune));
    EXPECT_FALSE(run.remembered().lastStation());
    ASSERT_TRUE(run.radio->ports.tuner.seek(api::SeekDirection::Up,
                                            glue_test::kRound));
    EXPECT_TRUE(run.remembered().lastStation());
    EXPECT_TRUE(run.radio->ports.tuner.status());
    EXPECT_TRUE(run.radio->ports.tuner.services());
    EXPECT_TRUE(run.radio->ports.audio.profile());
}

}  // namespace
