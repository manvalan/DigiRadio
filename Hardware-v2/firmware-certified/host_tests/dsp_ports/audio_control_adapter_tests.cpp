// uses-cert: stamp-file GOLD 8B2D-AB7B-A4F9-24E7
/// @file
/// Host tests of the audio control over the DSP task.

#include <gtest/gtest.h>

#include <variant>

#include "dsp_ports/audio_control_adapter.hpp"
#include "dsp_ports/factory_sound.hpp"
#include "dsp_ports_test_constants.hpp"
#include "scripted_dsp.hpp"
#include "shown_profile.hpp"
#include "task_bench.hpp"

namespace {

using api::PortFailure;
using dsp::DspState;
using dsp::SourceIndex;
using dsp_ports::test::ScriptedDsp;

/// Enhancement levels as a chip holding them would be read.
// uses-cert: stamp GOLD 6974-513A-38E2-B284
dsp::EnhancementLevels levelsAt(int percent)
{
    const auto level = dsp::EnhanceLevel::make(percent).value();
    return {level, level};
}

/// An adapter over a status the test publishes.
// uses-cert: stamp GOLD DF30-B745-B85B-2A84
struct AdapterBench {
    /// Publishes a state, with the chip on the radio input if it runs.
    // uses-cert: stamp GOLD FF4B-8F29-4C69-C5FB
    void publish(DspState state,
                 int percent = dsp::test::kLevelFull)
    {
        snapshot.publish({state, std::nullopt, dsp::AudioSettings{
            dsp_ports::test::kOtherDb, false, SourceIndex::Radio},
            {}, {}, levelsAt(percent)});
    }

    /// Commands of the adapter.
    dsp::AudioMailbox mailbox;
    /// Status the adapter reads.
    dsp::AudioSnapshot snapshot;
    /// Sound of the program.
    dsp_ports::FactorySound sound;
    /// The adapter under test.
    dsp_ports::AudioControlAdapter adapter{mailbox, snapshot, sound};
};

/// A profile the device can apply, from this source.
// uses-cert: stamp GOLD 3457-F73A-F9B8-A307
api::AudioProfileView asking(api::AudioSource source)
{
    api::AudioProfileView profile = dsp_ports::test::shownProfile();
    profile.source = source;
    profile.master = {
        dsp_ports::test::kAskedDb, dsp_ports::test::kAskedDb};
    return profile;
}

/// Applies on a running chip that answers every command with this cause.
// uses-cert: stamp GOLD 6B1F-485C-C987-FB91
PortFailure failureFor(dsp::DspError cause)
{
    AdapterBench bench;
    bench.publish(DspState::Running);
    ScriptedDsp chip{bench.mailbox, std::unexpected(cause)};
    return bench.adapter.apply(asking(api::AudioSource::Radio)).error();
}

/// Both calls on a chip in this state give this failure and send nothing.
// uses-cert: stamp GOLD 94AB-B5A3-C107-2F5E
void expectRefused(DspState state, PortFailure failure)
{
    AdapterBench bench;
    bench.publish(state);
    EXPECT_EQ(bench.adapter.profile().error(), failure);
    EXPECT_EQ(bench.adapter.apply(asking(api::AudioSource::Radio)).error(),
              failure);
    EXPECT_FALSE(bench.mailbox.takeNext());
}

}  // namespace

/// The profile is the published status.
// uses-cert: stamp GOLD 9C4D-B52C-522A-6C35
TEST(AudioControlAdapter, ShowsThePublishedStatus)
{
    AdapterBench bench;
    bench.publish(DspState::Running);
    const auto seen = bench.adapter.profile();
    ASSERT_TRUE(seen);
    EXPECT_EQ(seen->source, api::AudioSource::Radio);
    EXPECT_EQ(seen->master.leftDb, dsp_ports::test::kOtherDb);
}

/// The levels shown are those read from the chip, and a profile that
/// repeats them is accepted.
// uses-cert: stamp GOLD 473B-D2B6-24BB-FA65
TEST(AudioControlAdapter, ShowsAndAcceptsTheLevelsReadFromTheChip)
{
    AdapterBench bench;
    bench.publish(DspState::Running, dsp::test::kLevelHalf);
    const auto seen = bench.adapter.profile();
    ASSERT_TRUE(seen);
    EXPECT_EQ(seen->enhancements.stereoLevel, dsp::test::kLevelHalf);
    EXPECT_EQ(seen->enhancements.bassLevel, dsp::test::kLevelHalf);
    ScriptedDsp chip{bench.mailbox};
    EXPECT_TRUE(bench.adapter.apply(*seen));
}

/// Reading the profile reaches neither the bus nor the mailbox.
// uses-cert: stamp GOLD B1A7-ED2F-5080-3D06
TEST(AudioControlAdapter, ProfileNeverTouchesTheBus)
{
    dsp::test::TaskBench bench;
    bench.task.tick();
    dsp_ports::FactorySound sound;
    dsp_ports::AudioControlAdapter adapter{
        bench.mailbox, bench.snapshot, sound};
    const auto actions = bench.board.log.size();
    for (std::size_t i = 0; i < dsp_ports::test::kRepeatedReads; ++i) {
        ASSERT_TRUE(adapter.profile());
    }
    EXPECT_EQ(bench.board.log.size(), actions);
    EXPECT_FALSE(bench.mailbox.takeNext());
}

/// Without a running chip nothing is shown or sent.
// uses-cert: stamp GOLD AEB4-10E1-9849-2545
TEST(AudioControlAdapter, TellsWhyTheChipIsNotThere)
{
    expectRefused(DspState::AnalogOff, PortFailure::AnalogOff);
    expectRefused(DspState::Booting, PortFailure::NotBooted);
    expectRefused(DspState::Loading, PortFailure::NotBooted);
    expectRefused(DspState::Failed, PortFailure::NotBooted);
}

/// A running chip whose audio could not be read is not invented.
// uses-cert: stamp GOLD 7E15-9317-53F4-1E58
TEST(AudioControlAdapter, UnknownAudioIsUnavailable)
{
    AdapterBench bench;
    bench.snapshot.publish({DspState::Running, std::nullopt,
                            std::unexpected(dsp::DspError::Spi)});
    EXPECT_EQ(bench.adapter.profile().error(), PortFailure::Unavailable);
}

/// A changed source sends the selector, then the volume.
// uses-cert: stamp GOLD 6F25-5544-F9D0-007D
TEST(AudioControlAdapter, AppliesSourceThenVolume)
{
    AdapterBench bench;
    bench.publish(DspState::Running);
    ScriptedDsp chip{bench.mailbox};
    EXPECT_TRUE(bench.adapter.apply(asking(api::AudioSource::Bluetooth)));
    const auto seen = chip.commands();
    ASSERT_EQ(seen.size(), 2);
    EXPECT_EQ(std::get<dsp::SetSourceIndex>(seen.front()).source,
              SourceIndex::Bluetooth);
    EXPECT_EQ(std::get<dsp::SetVolumeDb>(seen.back()).db,
              dsp_ports::test::kAskedDb);
}

/// An unchanged source sends the volume alone.
// uses-cert: stamp GOLD F7BC-9493-9597-8C9F
TEST(AudioControlAdapter, DoesNotSelectTheSameSourceAgain)
{
    AdapterBench bench;
    bench.publish(DspState::Running);
    ScriptedDsp chip{bench.mailbox};
    EXPECT_TRUE(bench.adapter.apply(asking(api::AudioSource::Radio)));
    const auto seen = chip.commands();
    ASSERT_EQ(seen.size(), 1);
    EXPECT_TRUE(std::holds_alternative<dsp::SetVolumeDb>(seen.front()));
}

/// A rejected profile sends no command, even for its valid parts.
// uses-cert: stamp GOLD 4743-6C4E-24DF-5BD4
TEST(AudioControlAdapter, RejectedProfileWritesNothing)
{
    AdapterBench bench;
    bench.publish(DspState::Running);
    auto profile = asking(api::AudioSource::Bluetooth);
    profile.master.rightDb = dsp_ports::test::kOtherDb;
    EXPECT_EQ(bench.adapter.apply(profile).error(), PortFailure::Rejected);
    profile = asking(api::AudioSource::Bluetooth);
    profile.enhancements.bassLevel = dsp_ports::test::kSomeLevel;
    EXPECT_EQ(bench.adapter.apply(profile).error(), PortFailure::Rejected);
    EXPECT_FALSE(bench.mailbox.takeNext());
}

/// The failure of a command reaches the app.
// uses-cert: stamp GOLD AAA5-4680-3474-22BB
TEST(AudioControlAdapter, PassesOnTheFailureOfACommand)
{
    EXPECT_EQ(failureFor(dsp::DspError::NotPowered), PortFailure::AnalogOff);
    EXPECT_EQ(failureFor(dsp::DspError::BadArgument), PortFailure::Rejected);
}

/// A full mailbox is Unavailable; no answer at all is Timeout.
// uses-cert: stamp GOLD 7EEA-A49A-26AD-61DC
TEST(AudioControlAdapter, TellsABusyFromASilentTask)
{
    AdapterBench bench;
    bench.publish(DspState::Running);
    const auto profile = asking(api::AudioSource::Radio);
    EXPECT_EQ(bench.adapter.apply(profile).error(), PortFailure::Timeout);
    while (bench.mailbox.submit(dsp::Mute{})) {
    }
    EXPECT_EQ(bench.adapter.apply(profile).error(),
              PortFailure::Unavailable);
}
