// uses-cert: stamp-file GOLD 6E05-07CE-6102-A1C1
/// @file
/// Host tests of the audio control over the DSP task.

#include <gtest/gtest.h>

#include <chrono>
#include <expected>
#include <variant>

#include "dsp_ports/audio_control_adapter.hpp"
#include "dsp_ports/factory_sound.hpp"
#include "dsp_ports_test_constants.hpp"
#include "fixed_source.hpp"
#include "scripted_dsp.hpp"
#include "shown_profile.hpp"
#include "task_bench.hpp"

namespace {

using api::PortFailure;
using dsp::DspState;
using dsp::SourceIndex;
using dsp_ports::test::ScriptedDsp;

/// Enhancement levels as a chip holding them would be read.
// uses-cert: stamp GOLD 8C5D-C00D-050C-3D9C
dsp::EnhancementLevels levelsAt(int percent)
{
    const auto level = dsp::EnhanceLevel::make(percent).value();
    return {level, level};
}

/// An adapter over a status the test publishes.
// uses-cert: stamp GOLD 6F41-9DDF-8187-B79C
struct AdapterBench {
    /// Publishes a state, with the chip on the radio input if it runs.
    // uses-cert: stamp GOLD 566F-005F-859F-5D21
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
    /// The source chosen.
    dsp_ports::test::FixedSource source;
    /// The adapter under test.
    dsp_ports::AudioControlAdapter adapter{
        mailbox, snapshot, sound, source};
};

/// A profile the device can apply, from this source.
// uses-cert: stamp GOLD 6906-9517-5D97-4B1B
api::AudioProfileView asking(api::AudioSource source)
{
    api::AudioProfileView profile = dsp_ports::test::shownProfile();
    profile.source = source;
    profile.master = {
        dsp_ports::test::kAskedDb, dsp_ports::test::kAskedDb};
    return profile;
}

/// Applies on a running chip that answers every command with this cause.
// uses-cert: stamp GOLD E36C-D225-CFB6-5DFD
PortFailure failureFor(dsp::DspError cause)
{
    AdapterBench bench;
    bench.publish(DspState::Running);
    ScriptedDsp chip{bench.mailbox, std::unexpected(cause)};
    return bench.adapter.apply(asking(api::AudioSource::Radio)).error();
}

/// Both calls on a chip in this state give this failure and send nothing.
// uses-cert: stamp GOLD 2FA5-9FCB-FD7E-516F
void expectRefused(DspState state, PortFailure failure)
{
    AdapterBench bench;
    bench.publish(state);
    EXPECT_EQ(bench.adapter.profile().error(), failure);
    EXPECT_EQ(bench.adapter.apply(asking(api::AudioSource::Radio)).error(),
              failure);
    EXPECT_FALSE(bench.mailbox.takeNext());
}

/// Applies on a running chip that answers each command that late.
// uses-cert: stamp GOLD 61F2-D0EA-0CD7-8038
std::expected<void, PortFailure> appliedWhenLate(
    api::AudioSource source, std::chrono::milliseconds after)
{
    AdapterBench bench;
    bench.publish(DspState::Running);
    ScriptedDsp chip{bench.mailbox, dsp_ports::test::Outcome(), after};
    return bench.adapter.apply(asking(source));
}

}  // namespace

/// The source command waits as long as the route, not longer.
// uses-cert: stamp GOLD AB80-C9D3-821D-D0BD
TEST(AudioControlAdapter, ASourceCommandWaitsTheRouteTime)
{
    EXPECT_EQ(appliedWhenLate(api::AudioSource::Bluetooth,
                              dsp_ports::test::kPastRouteWait),
              std::unexpected(PortFailure::Timeout));
}

/// The volume command waits as long as a volume set, not longer.
// uses-cert: stamp GOLD 477D-208A-C28A-D30B
TEST(AudioControlAdapter, AVolumeCommandWaitsTheVolumeTime)
{
    EXPECT_EQ(appliedWhenLate(api::AudioSource::Radio,
                              dsp_ports::test::kPastVolumeWait),
              std::unexpected(PortFailure::Timeout));
}

/// A change of source that takes most of the route time is still in time.
// uses-cert: stamp GOLD FCF1-9EFB-0446-CE8E
TEST(AudioControlAdapter, ASlowSourceCommandIsStillInTime)
{
    EXPECT_TRUE(appliedWhenLate(api::AudioSource::Bluetooth,
                                dsp_ports::test::kSlowRouteAnswer));
}

/// A volume that takes most of the volume time is still in time.
// uses-cert: stamp GOLD 5192-6ECA-6037-5A5F
TEST(AudioControlAdapter, ASlowVolumeCommandIsStillInTime)
{
    EXPECT_TRUE(appliedWhenLate(api::AudioSource::Radio,
                                dsp_ports::test::kSlowVolumeAnswer));
}

/// The profile is the published status.
// uses-cert: stamp GOLD A7B0-2E77-3B69-8C74
TEST(AudioControlAdapter, ShowsThePublishedStatus)
{
    AdapterBench bench;
    bench.publish(DspState::Running);
    const auto seen = bench.adapter.profile();
    ASSERT_TRUE(seen);
    EXPECT_EQ(seen->source, api::AudioSource::Radio);
    EXPECT_EQ(seen->master.leftDb, dsp_ports::test::kOtherDb);
}

/// The source shown is the chosen one, also with the chip on another input,
/// and a profile that repeats it sends no selector command.
// uses-cert: stamp GOLD 2A34-3D1A-5568-735E
TEST(AudioControlAdapter, ShowsTheChosenSourceNotTheInputOfTheChip)
{
    AdapterBench bench;
    bench.publish(DspState::Running);
    bench.source.chosen = svc::AudioSource::Bluetooth;
    const auto seen = bench.adapter.profile();
    ASSERT_TRUE(seen);
    EXPECT_EQ(seen->source, api::AudioSource::Bluetooth);
    ScriptedDsp chip{bench.mailbox};
    EXPECT_TRUE(bench.adapter.apply(asking(api::AudioSource::Bluetooth)));
    const auto sent = chip.commands();
    ASSERT_EQ(sent.size(), 1);
    EXPECT_TRUE(std::holds_alternative<dsp::SetVolumeDb>(sent.front()));
}

/// The levels shown are those read from the chip, and a profile that
/// repeats them is accepted.
// uses-cert: stamp GOLD 5E80-C7B4-0B8E-C3A6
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
// uses-cert: stamp GOLD FA25-536E-CD51-8589
TEST(AudioControlAdapter, ProfileNeverTouchesTheBus)
{
    dsp::test::TaskBench bench;
    bench.task.tick();
    dsp_ports::FactorySound sound;
    dsp_ports::test::FixedSource source;
    dsp_ports::AudioControlAdapter adapter{
        bench.mailbox, bench.snapshot, sound, source};
    const auto actions = bench.board.log.size();
    for (std::size_t i = 0; i < dsp_ports::test::kRepeatedReads; ++i) {
        ASSERT_TRUE(adapter.profile());
    }
    EXPECT_EQ(bench.board.log.size(), actions);
    EXPECT_FALSE(bench.mailbox.takeNext());
}

/// Without a running chip nothing is shown or sent.
// uses-cert: stamp GOLD C586-B656-45EC-FA07
TEST(AudioControlAdapter, TellsWhyTheChipIsNotThere)
{
    expectRefused(DspState::AnalogOff, PortFailure::AnalogOff);
    expectRefused(DspState::Booting, PortFailure::NotBooted);
    expectRefused(DspState::Loading, PortFailure::NotBooted);
    expectRefused(DspState::Failed, PortFailure::NotBooted);
}

/// A running chip whose audio could not be read is not invented.
// uses-cert: stamp GOLD 5FB7-8C4F-C7F7-F2FB
TEST(AudioControlAdapter, UnknownAudioIsUnavailable)
{
    AdapterBench bench;
    bench.snapshot.publish({DspState::Running, std::nullopt,
                            std::unexpected(dsp::DspError::Spi)});
    EXPECT_EQ(bench.adapter.profile().error(), PortFailure::Unavailable);
}

/// A changed source sends the selector, then the volume.
// uses-cert: stamp GOLD CFB0-D15C-382D-98F8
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
// uses-cert: stamp GOLD CEC8-55E7-BDB1-3629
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
// uses-cert: stamp GOLD 066C-87F9-F5B5-C11A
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
// uses-cert: stamp GOLD C8D6-A611-67B3-5DEA
TEST(AudioControlAdapter, PassesOnTheFailureOfACommand)
{
    EXPECT_EQ(failureFor(dsp::DspError::NotPowered), PortFailure::AnalogOff);
    EXPECT_EQ(failureFor(dsp::DspError::BadArgument), PortFailure::Rejected);
}

/// A full mailbox is Unavailable; no answer at all is Timeout.
// uses-cert: stamp GOLD 5A8C-479F-30CC-CA73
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
