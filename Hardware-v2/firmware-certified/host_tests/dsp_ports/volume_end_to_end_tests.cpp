// uses-cert: stamp-file GOLD 665D-3FC0-6105-53E3
/// @file
/// The volume port against the real DSP task tick on a fake chip, each in
/// its own thread. Also run under ThreadSanitizer.

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <stop_token>
#include <thread>

#include "dsp/cell_read.hpp"
#include "dsp_ports/volume_adapter.hpp"
#include "dsp_ports_test_constants.hpp"
#include "task_bench.hpp"

namespace {

/// The DSP task in its own thread, over a chip that has been ticked once.
// uses-cert: stamp GOLD 4A11-4F3D-91FE-BD56
class TickingDsp {
public:
    /// Ticks once, then keeps ticking.
    // uses-cert: stamp GOLD 2C1C-322A-F55B-05E9
    explicit TickingDsp(dsp::test::TaskBench& bench)
    {
        bench.task.tick();
        thread_ = std::jthread([&bench](const std::stop_token& stop) {
            while (!stop.stop_requested()) {
                bench.task.tick();
                std::this_thread::yield();
            }
        });
    }

    /// Stops the task; the bench may then be read.
    // uses-cert: stamp GOLD E383-8A68-E52C-BA35
    void stop()
    {
        thread_.request_stop();
        thread_.join();
    }

private:
    std::jthread thread_;
};

/// The word a cell of the chip holds.
// uses-cert: stamp GOLD 21C6-9678-DB8B-CA18
std::int32_t wordIn(dsp::test::TaskBench& bench, std::uint16_t cell)
{
    return dsp::readCellWord(bench.board.bus, cell).value();
}

/// What a set answers, and how many actions on the board it caused.
// uses-cert: stamp GOLD F01F-5467-D88E-2C1C
std::pair<std::expected<void, svc::VolumeError>, std::size_t> setOn(
    dsp::test::TaskBench& bench)
{
    TickingDsp task{bench};
    const auto before = bench.board.log.size();
    dsp_ports::VolumeAdapter adapter{bench.mailbox};
    const auto answer = adapter.setVolume(dsp_ports::test::kAskedLevel);
    task.stop();
    return {answer, bench.board.log.size() - before};
}

/// Sets two levels in turn, many times.
// uses-cert: stamp GOLD A6F2-2834-64DC-792A
void setRepeatedly(svc::IVolume& volume)
{
    for (std::size_t i = 0; i < dsp_ports::test::kConcurrentSets; ++i) {
        EXPECT_TRUE(volume.setVolume(dsp_ports::test::kQuietestLevel));
        EXPECT_TRUE(volume.setVolume(dsp_ports::test::kAskedLevel));
    }
}

}  // namespace

/// The radio starts silent; a set raises both channels to the word of the
/// level and, with the loudness off, leaves the loudness cell alone.
// uses-cert: stamp GOLD A323-C9EE-22F8-4C48
TEST(VolumeEndToEnd, RaisesTheSilentChipToTheLevel)
{
    dsp::test::TaskBench bench;
    const auto loudness = wordIn(bench, dsp::kCellLoudnessLevel);
    TickingDsp task{bench};
    const auto silent = bench.controls.settings();
    dsp_ports::VolumeAdapter adapter{bench.mailbox};
    const auto set = adapter.setVolume(dsp_ports::test::kAskedLevel);
    task.stop();
    EXPECT_TRUE(set);
    for (const auto cell :
         {dsp::kCellMasterVolLeft, dsp::kCellMasterVolRight}) {
        EXPECT_EQ(wordIn(bench, cell), dsp_ports::test::kAskedLevelWord);
    }
    EXPECT_EQ(wordIn(bench, dsp::kCellLoudnessLevel), loudness);
}

/// Without the analog supply a set is refused and the chip left alone.
// uses-cert: stamp GOLD 872E-4143-7D4C-CEFD
TEST(VolumeEndToEnd, RefusesWithoutSupply)
{
    dsp::test::TaskBench bench;
    bench.board.power.switchOff();
    const auto [answer, actions] = setOn(bench);
    EXPECT_EQ(answer, std::unexpected(svc::VolumeError::NotReady));
    EXPECT_EQ(actions, 0);
}

/// While the program does not run a set is refused without touching the
/// bus. The task answers Unhealthy then, so the port says Failed.
// uses-cert: stamp GOLD F527-CA44-E08D-6927
TEST(VolumeEndToEnd, RefusesWhileNotRunning)
{
    dsp::test::TaskBench bench;
    bench.serve(dsp::test::kPllLockAddress, dsp::test::kSilentLow);
    const auto [answer, actions] = setOn(bench);
    EXPECT_EQ(bench.service.state(), dsp::DspState::Failed);
    EXPECT_EQ(answer, std::unexpected(svc::VolumeError::Failed));
    EXPECT_EQ(actions, 0);
}

/// Two tasks, such as HTTP and an alarm, may set the volume at once.
// uses-cert: stamp GOLD 5C10-CEDB-366D-5F97
TEST(VolumeEndToEnd, ServesTwoTasksAtOnce)
{
    dsp::test::TaskBench bench;
    TickingDsp task{bench};
    dsp_ports::VolumeAdapter adapter{bench.mailbox};
    {
        std::jthread other{setRepeatedly, std::ref(adapter)};
        setRepeatedly(adapter);
    }
    task.stop();
    EXPECT_EQ(wordIn(bench, dsp::kCellMasterVolLeft),
              dsp_ports::test::kAskedLevelWord);
}
