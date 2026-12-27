// uses-cert: stamp-file GOLD CD8C-C035-8FC3-D029
/// @file
/// The audio control against the real DSP task tick on a fake chip, each in
/// its own thread. Also run under ThreadSanitizer.

#include <gtest/gtest.h>

#include <stop_token>
#include <thread>

#include "api/audio_codec.hpp"
#include "dsp_ports/audio_control_adapter.hpp"
#include "dsp_ports/factory_sound.hpp"
#include "mixer_bench.hpp"
#include "dsp_ports_test_constants.hpp"
#include "fixed_source.hpp"
#include "shown_profile.hpp"
#include "task_bench.hpp"
#include "task_thread.hpp"

using dsp_ports::test::runTask;

namespace {

namespace mix = dsp::mixer;

/// The mixer adapter over the real task, the program started.
// uses-cert: stamp GOLD 3CCB-1013-94A9-22D7
struct MixerOverTask {
    // uses-cert: stamp GOLD 7A50-8282-B48C-89FC
    MixerOverTask() { bench.task.tick(); }

    /// Asks the change while the task runs in its own thread.
    // uses-cert: stamp GOLD B27A-D417-23A6-7B64
    std::expected<void, dsp::MixerRefusal> apply(
        const std::vector<dsp::MixerChange>& changes)
    {
        std::jthread dspTask{runTask, std::ref(bench.task)};
        return adapter.apply(changes);
    }

    dsp::test::TaskBench bench;
    dsp_ports::test::StillSource source;
    dsp_ports::test::SavedVolume saved;
    dsp_ports::MixerAdapter adapter{
        {bench.mailbox, bench.snapshot, source, saved}};
};

/// The speaker unmuted, listed before a lowering of the radio.
const std::vector<dsp::MixerChange> kUnmuteThenLower{
    mix::SetOutputMute{
        dsp::MixerOutput::BtSpeaker, dsp::MuteState::Passing},
    mix::SetInputLevel{
        dsp::MixerInput::Radio, dsp_ports::test::kLoweredTrim}};

}  // namespace

/// The adapter of the app over the real task on a fake chip.
// uses-cert: stamp GOLD BBA8-14B6-92BF-3D03
struct AdapterOverTask : dsp::test::TaskBench {
    /// Sound of the program.
    dsp_ports::FactorySound sound;
    /// The source chosen.
    dsp_ports::test::FixedSource source;
    /// The adapter under test.
    dsp_ports::AudioControlAdapter adapter{
        mailbox, snapshot, sound, source};
};

/// The applied source and volume reach the chip; the profile shows the
/// volume, and the source that is chosen, which the adapter does not set.
// uses-cert: stamp GOLD 825F-3292-0804-CCAC
TEST(AudioControlEndToEnd, AppliesAProfileThroughTheTask)
{
    AdapterOverTask bench;
    bench.task.tick();
    api::AudioProfileView wanted = dsp_ports::test::shownProfile();
    wanted.source = api::AudioSource::Bluetooth;
    wanted.master = {
        dsp_ports::test::kAskedDb, dsp_ports::test::kAskedDb};
    std::jthread dspTask{runTask, std::ref(bench.task)};
    const auto applied = bench.adapter.apply(wanted);
    const auto seen = bench.adapter.profile();
    dspTask.request_stop();
    dspTask.join();
    ASSERT_TRUE(applied);
    ASSERT_TRUE(seen);
    EXPECT_EQ(seen->source, api::AudioSource::Radio);
    EXPECT_EQ(seen->master.leftDb, dsp_ports::test::kAskedDb);
    EXPECT_EQ(bench.controls.settings()->source,
              dsp::SourceIndex::Bluetooth);
}

/// The body of GET, sent back as PUT, goes through the JSON and is accepted.
// uses-cert: stamp GOLD D92C-37C2-B75D-7166
TEST(DspPortsEndToEnd, AcceptsTheBodyItGave)
{
    AdapterOverTask bench;
    bench.task.tick();
    const auto seen = bench.adapter.profile();
    ASSERT_TRUE(seen);
    const auto put =
        api::parseAudioProfile(api::serializeAudioProfile(*seen));
    ASSERT_TRUE(put);
    std::jthread dspTask{runTask, std::ref(bench.task)};
    const auto applied = bench.adapter.apply(*put);
    dspTask.request_stop();
    dspTask.join();
    EXPECT_TRUE(applied);
}

/// The body of GET of a muted chip, sent back as PUT, is accepted.
// uses-cert: stamp GOLD 2326-1C3D-BFFE-EDD5
TEST(DspPortsEndToEnd, AcceptsTheBodyOfASilentChip)
{
    AdapterOverTask bench;
    bench.preload(dsp::test::kMasterVolLeftCellV6, dsp::test::kSilenceWord);
    bench.preload(dsp::test::kMasterVolRightCellV6, dsp::test::kSilenceWord);
    bench.task.tick();
    const auto seen = bench.adapter.profile();
    ASSERT_TRUE(seen);
    EXPECT_EQ(seen->master.leftDb, dsp_ports::test::kShownSilenceDb);
    const auto put =
        api::parseAudioProfile(api::serializeAudioProfile(*seen));
    ASSERT_TRUE(put);
    std::jthread dspTask{runTask, std::ref(bench.task)};
    const auto applied = bench.adapter.apply(*put);
    dspTask.request_stop();
    dspTask.join();
    EXPECT_TRUE(applied);
}

/// Under a hold the unmute of the speaker is an opening and is refused; the
/// lowering asked with it, listed after, is carried out first.
// uses-cert: stamp GOLD 5D46-9EE3-B1D2-7272
TEST(DspPortsEndToEnd, AHoldRefusesTheUnmuteAfterTheLowering)
{
    MixerOverTask rig;
    ASSERT_TRUE(rig.apply({mix::SetOutputMute{
        dsp::MixerOutput::BtSpeaker, dsp::MuteState::Muted}}));
    rig.bench.hold.hold(dsp::HoldReason::Standby);
    const auto applied = rig.apply(kUnmuteThenLower);
    ASSERT_FALSE(applied);
    EXPECT_EQ(applied.error(), dsp::MixerRefusal::HeldStandby);
    const auto chip = rig.bench.snapshot.mixer();
    ASSERT_TRUE(chip);
    EXPECT_DOUBLE_EQ(chip->trims.front().decibels(),
                     dsp_ports::test::kLoweredTrimDb);
    EXPECT_EQ(chip->outputMute, dsp::MuteState::Muted);
}

/// With every input closed the mixer shows the levels read from the chip,
/// not the stored ones.
// uses-cert: stamp GOLD 9F90-479C-93AA-F34A
TEST(DspPortsEndToEnd, ShowsTheChipMixerWithEveryInputClosed)
{
    MixerOverTask rig;
    rig.bench.preload(dsp::test::kInputRadioLeftCell,
                      dsp::test::kClosedInputWord);
    ASSERT_TRUE(rig.bench.served(
        dsp::SetVolumeDb{dsp_ports::test::kWantedVolumeDb}));
    ASSERT_TRUE(rig.bench.served(dsp::PathCommand{dsp::SetSourceTrim{
        dsp::TrimInput::Bluetooth,
        dsp::TrimGain::make(dsp_ports::test::kChipTrimDb).value()}}));
    const auto view = rig.adapter.view();
    EXPECT_EQ(view.state.output(dsp::MixerOutput::BtSpeaker).level.value(),
              dsp_ports::test::kWantedVolume);
    EXPECT_EQ(view.state.input(dsp::MixerInput::Bluetooth).level.value(),
              dsp_ports::test::kChipTrim);
}
