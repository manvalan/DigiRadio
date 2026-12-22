// uses-cert: stamp-file GOLD 256F-0199-ED85-7837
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

namespace {

/// Ticks until asked to stop.
// uses-cert: stamp GOLD B7D0-4858-BC5A-6628
void runTask(const std::stop_token& stop, dsp::DspTaskTick& task)
{
    while (!stop.stop_requested()) {
        task.tick();
        std::this_thread::yield();
    }
}

}  // namespace

/// The applied source and volume reach the chip and show in the profile.
// uses-cert: stamp GOLD 83B9-D57C-D381-7F63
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
// uses-cert: stamp GOLD 73E9-9FD9-ABE3-89E0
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
// uses-cert: stamp GOLD 6D58-0850-9FEB-35F1
TEST(DspPortsEndToEnd, AcceptsTheBodyOfASilentChip)
{
    dsp::test::TaskBench bench;
    bench.preload(dsp::test::kMasterVolLeftCell, dsp::test::kSilenceWord);
    bench.preload(dsp::test::kMasterVolRightCell, dsp::test::kSilenceWord);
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
