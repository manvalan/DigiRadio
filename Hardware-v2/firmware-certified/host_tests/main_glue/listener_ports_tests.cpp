// uses-cert: stamp-file GOLD 902E-0167-9469-CF90
/// @file
/// What the routes do is routed by the selector and recorded.

#include <gtest/gtest.h>

#include <string>

#include "main_glue/main_glue_rig.hpp"

namespace {

using glue_test::Board;
using glue_test::Radio;

/// A board with the supply on and the services past their restore.
// uses-cert: stamp GOLD 8FA9-4946-55E9-5236
struct Running {
    // uses-cert: stamp GOLD D883-54B1-0C10-442A
    Running()
    {
        board.dsp.on = true;
        radio.emplace(board);
        radio->run(glue_test::kRoundsNotReady);
        board.log.clear();
    }

    /// What is remembered.
    // uses-cert: stamp GOLD 9E3C-34FB-EADA-9C08
    svc::PlaybackState remembered() const
    {
        return radio->side.library.playback.current();
    }

    Board board;
    std::optional<Radio> radio;
};

/// A profile at the quiet volume with that source.
// uses-cert: stamp GOLD F5EB-1F12-1AF0-F0C7
api::AudioProfileView quiet(api::AudioSource source)
{
    api::AudioProfileView profile{};
    profile.source = source;
    profile.master = {glue_test::kQuietDb, glue_test::kQuietDb};
    return profile;
}

// uses-cert: stamp GOLD 991A-3201-3226-394F
TEST(ListenerPorts, ARefusedProfileRoutesAndRecordsNothing)
{
    Running run;
    const auto before = run.remembered();
    run.board.audio.failure = api::PortFailure::Rejected;
    EXPECT_FALSE(run.radio->ports.audio.apply(quiet(api::AudioSource::Beep)));
    EXPECT_EQ(run.board.log, glue_test::Log{});
    EXPECT_EQ(run.remembered(), before);
}

// uses-cert: stamp GOLD 6D75-87EF-2DAA-7D29
TEST(ListenerPorts, ASourceChangeGoesThroughTheSelector)
{
    Running run;
    EXPECT_TRUE(run.radio->ports.audio.apply(quiet(api::AudioSource::Beep)));
    const std::string route =
        "route " + std::to_string(static_cast<int>(svc::AudioSource::Beep));
    EXPECT_EQ(run.board.log, (glue_test::Log{"mute", route, "unmute"}));
    // The DSP port was given its own source: only the selector moves it.
    EXPECT_EQ(run.board.audio.now.source, api::AudioSource::Radio);
    // A beep is not what the listener wants to find at the next power-on.
    EXPECT_EQ(run.remembered().source(), svc::AudioSource::Fm);
    EXPECT_EQ(run.remembered().volume(), glue_test::kQuietLevel);
}

// uses-cert: stamp GOLD 5DCE-E2C8-4757-429F
TEST(ListenerPorts, BluetoothIsNotASourceOfThisHardware)
{
    Running run;
    const auto applied =
        run.radio->ports.audio.apply(quiet(api::AudioSource::Bluetooth));
    ASSERT_FALSE(applied);
    EXPECT_EQ(applied.error(), api::PortFailure::Rejected);
    EXPECT_EQ(run.remembered().source(), svc::AudioSource::Fm);
}

// uses-cert: stamp GOLD 3082-3F5A-96D1-DF81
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

// uses-cert: stamp GOLD 7A19-CB52-C595-DCF2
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
