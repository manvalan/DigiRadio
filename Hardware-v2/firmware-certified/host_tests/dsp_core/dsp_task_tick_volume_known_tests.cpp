// uses-cert: stamp-file GOLD 971C-7F0F-B086-C86A
/// @file
/// Host tests of when the gate of the sound knows the volume after the chip
/// was away (lent, or being loaded). The wake sequence of the alarm lowers
/// the volume under a hold, which passes only on a known volume.

#include <gtest/gtest.h>

#include <expected>

#include "dsp/dsp_constants.hpp"
#include "dsp_test_constants.hpp"
#include "mailbox_test_constants.hpp"
#include "task_bench.hpp"

namespace {

using dsp::test::TaskBench;

/// The chip lent away for a while, after it had been running.
// uses-cert: stamp GOLD DE9B-CFA3-730C-F28E
void lend(TaskBench& bench)
{
    bench.task.tick();
    ASSERT_TRUE(bench.service.beginMaintenance());
    bench.task.tick();
}

/// The volume the gate would judge: the one last published.
// uses-cert: stamp GOLD 003B-ECD1-AF70-696E
std::expected<double, dsp::DspError> publishedVolume(const TaskBench& bench)
{
    const auto audio = bench.snapshot.latest().audio;
    if (!audio) {
        return std::unexpected(audio.error());
    }
    return audio->volumeDb;
}

}  // namespace

/// Before Running the volume read earlier is forgotten and even a descent
/// is refused.
// uses-cert: stamp GOLD D15D-895C-8748-2765
TEST(DspTaskTickVolumeKnown, BeforeRunningEveryCommandIsRefused)
{
    TaskBench bench;
    lend(bench);
    EXPECT_EQ(publishedVolume(bench).error(), dsp::DspError::Busy);
    const auto down = bench.served(dsp::SetVolumeDb{dsp::test::kMidDb});
    EXPECT_EQ(down.error(), dsp::DspError::Busy);
}

/// The first Running tick after the download reads the chip before it
/// serves: a descent under a hold is accepted in that very tick.
// uses-cert: stamp GOLD 677F-8EDB-CF4E-3376
TEST(DspTaskTickVolumeKnown, FirstRunningTickAcceptsADescent)
{
    TaskBench bench;
    lend(bench);
    bench.hold.hold(dsp::HoldReason::Standby);
    bench.service.endMaintenance();
    EXPECT_TRUE(bench.served(dsp::SetVolumeDb{dsp::test::kMidDb}));
    EXPECT_EQ(publishedVolume(bench), dsp::test::kMidDb);
}

/// The volume is judged, not merely let through: under the same hold a rise
/// above the one of the chip is refused.
// uses-cert: stamp GOLD 4700-FAC9-AAD9-FAF4
TEST(DspTaskTickVolumeKnown, FirstRunningTickRefusesARise)
{
    TaskBench bench;
    bench.hold.hold(dsp::HoldReason::Standby);
    const auto rise = bench.served(dsp::SetVolumeDb{dsp::test::kFullDb});
    EXPECT_EQ(rise.error(), dsp::DspError::HeldStandby);
    EXPECT_EQ(publishedVolume(bench), dsp::test::kStartDb);
}

/// While the chip cannot be read (a floating volume cell; all inputs closed
/// read as no source since v0.14.2) the volume stays unknown, the descent is
/// refused, and every tick reads again until it works.
// uses-cert: stamp GOLD AA8C-956E-29EA-0FA0
TEST(DspTaskTickVolumeKnown, AFailedReadRefusesTheDescentAndIsRetried)
{
    TaskBench bench;
    bench.preload(dsp::test::kMasterVolLeftCellV6, dsp::kFloatingCellWord);
    bench.hold.hold(dsp::HoldReason::Standby);
    const auto down = bench.served(dsp::SetVolumeDb{dsp::test::kMidDb});
    EXPECT_EQ(down.error(), dsp::DspError::HeldStandby);
    bench.task.tick();
    EXPECT_FALSE(publishedVolume(bench));
    bench.preload(dsp::test::kMasterVolLeftCellV6, dsp::test::kStartWord);
    EXPECT_TRUE(bench.served(dsp::SetVolumeDb{dsp::test::kMidDb}));
}
