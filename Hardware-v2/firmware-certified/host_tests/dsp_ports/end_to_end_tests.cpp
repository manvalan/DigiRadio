// uses-cert: stamp-file GOLD B442-949A-ED87-60E4
/// @file
/// The audio control against the real DSP task tick on a fake chip, each in
/// its own thread. Also run under ThreadSanitizer.

#include <gtest/gtest.h>

#include <stop_token>
#include <thread>

#include "audio_test_profile.hpp"
#include "dsp_ports/audio_control_adapter.hpp"
#include "dsp_ports/factory_sound.hpp"
#include "dsp_ports_test_constants.hpp"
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
// uses-cert: stamp GOLD 6977-A0B7-758B-9445
TEST(AudioControlEndToEnd, AppliesAProfileThroughTheTask)
{
    dsp::test::TaskBench bench;
    bench.task.tick();
    dsp_ports::FactorySound sound;
    dsp_ports::AudioControlAdapter adapter{
        bench.mailbox, bench.snapshot, sound};
    api::AudioProfileView wanted = api_test::factoryProfile();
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
