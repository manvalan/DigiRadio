// uses-cert: stamp-file GOLD 46E3-E63A-B83F-ACDE
/// @file
/// The audio control against the real DSP task tick on a fake chip, each in
/// its own thread. Also run under ThreadSanitizer.

#include <gtest/gtest.h>

#include <stop_token>
#include <thread>

#include "api/audio_codec.hpp"
#include "dsp_ports/audio_control_adapter.hpp"
#include "dsp_ports/factory_sound.hpp"
#include "dsp_ports_test_constants.hpp"
#include "shown_profile.hpp"
#include "task_bench.hpp"
#include "task_thread.hpp"

using dsp_ports::test::runTask;

/// The applied source and volume reach the chip and show in the profile.
// uses-cert: stamp GOLD E375-8656-7D1F-6E9C
TEST(AudioControlEndToEnd, AppliesAProfileThroughTheTask)
{
    dsp::test::TaskBench bench;
    bench.task.tick();
    dsp_ports::FactorySound sound;
    dsp_ports::AudioControlAdapter adapter{
        bench.mailbox, bench.snapshot, sound};
    api::AudioProfileView wanted = dsp_ports::test::shownProfile();
    wanted.source = api::AudioSource::Bluetooth;
    wanted.master = {
        dsp_ports::test::kAskedDb, dsp_ports::test::kAskedDb};
    std::jthread dspTask{runTask, std::ref(bench.task)};
    const auto applied = adapter.apply(wanted);
    const auto seen = adapter.profile();
    dspTask.request_stop();
    dspTask.join();
    ASSERT_TRUE(applied);
    ASSERT_TRUE(seen);
    EXPECT_EQ(seen->source, api::AudioSource::Bluetooth);
    EXPECT_EQ(seen->master.leftDb, dsp_ports::test::kAskedDb);
    EXPECT_EQ(bench.controls.settings()->source,
              dsp::SourceIndex::Bluetooth);
}

/// The body of GET, sent back as PUT, goes through the JSON and is accepted.
// uses-cert: stamp GOLD A480-E1C7-8359-FE81
TEST(DspPortsEndToEnd, AcceptsTheBodyItGave)
{
    dsp::test::TaskBench bench;
    bench.task.tick();
    dsp_ports::FactorySound sound;
    dsp_ports::AudioControlAdapter adapter{
        bench.mailbox, bench.snapshot, sound};
    const auto seen = adapter.profile();
    ASSERT_TRUE(seen);
    const auto put =
        api::parseAudioProfile(api::serializeAudioProfile(*seen));
    ASSERT_TRUE(put);
    std::jthread dspTask{runTask, std::ref(bench.task)};
    const auto applied = adapter.apply(*put);
    dspTask.request_stop();
    dspTask.join();
    EXPECT_TRUE(applied);
}

/// The body of GET of a muted chip, sent back as PUT, is accepted.
// uses-cert: stamp GOLD D4DE-6F3D-09B7-4C7F
TEST(DspPortsEndToEnd, AcceptsTheBodyOfASilentChip)
{
    dsp::test::TaskBench bench;
    bench.preload(dsp::test::kMasterVolLeftCellV6, dsp::test::kSilenceWord);
    bench.preload(dsp::test::kMasterVolRightCellV6, dsp::test::kSilenceWord);
    bench.task.tick();
    dsp_ports::FactorySound sound;
    dsp_ports::AudioControlAdapter adapter{
        bench.mailbox, bench.snapshot, sound};
    const auto seen = adapter.profile();
    ASSERT_TRUE(seen);
    EXPECT_EQ(seen->master.leftDb, dsp_ports::test::kShownSilenceDb);
    const auto put =
        api::parseAudioProfile(api::serializeAudioProfile(*seen));
    ASSERT_TRUE(put);
    std::jthread dspTask{runTask, std::ref(bench.task)};
    const auto applied = adapter.apply(*put);
    dspTask.request_stop();
    dspTask.join();
    EXPECT_TRUE(applied);
}
