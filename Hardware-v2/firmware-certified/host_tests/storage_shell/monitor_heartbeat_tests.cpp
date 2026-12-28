// uses-cert: stamp-file GOLD 83E5-F8EA-6CC0-F1F9
/// @file
/// Host tests of the fs task in the heartbeat monitor, also through a whole
/// format of U3 with every block at its worst.

#include <gtest/gtest.h>

#include "boot/boot_constants.hpp"
#include "external_flash_test_constants.hpp"
#include "fake_littlefs_api.hpp"
#include "storage_core/fake_ota_state.hpp"
#include "storage/fs_task_constants.hpp"
#include "storage_shell/fs_task_plan.hpp"
#include "storage_shell/littlefs_volume.hpp"
#include "storage_shell/monitor_heartbeat.hpp"
#include "storage_shell/storage_shell_constants.hpp"

namespace {

/// Uptime the test sets.
// uses-cert: stamp GOLD 7121-7A3C-FCD3-FE03
class SetClock final : public core::IMonotonicClock {
public:
    // uses-cert: stamp GOLD 02D9-6610-DEB4-3479
    [[nodiscard]] core::Instant<core::ms> now() const override
    {
        return at;
    }

    core::Instant<core::ms> at{core::Delay<core::ms>{0}};
};

/// The fakes under the volume.
// uses-cert: stamp GOLD 195D-9DA8-6B78-4B3A
struct Fakes {
    storage_test::FakeAttach attach;
    storage_test::FakeLittleFs library;
    storage_test::LoggingYield yield{library.log};
    storage_test::FakeOtaState ota;
    storage_test::RecordingProgress progress;
};

/// The volume beating in a monitor where the fs task is registered.
// uses-cert: stamp GOLD 1C00-ECCF-B0C4-400F
struct Rig : Fakes {
    // uses-cert: stamp GOLD 3BA7-2A2C-F740-0699
    Rig()
    {
        EXPECT_TRUE(
            monitor.registerTask(boot::TaskId::Fs, clock.at).has_value());
    }

    boot::HeartbeatMonitor monitor;
    SetClock clock;
    storage_shell::MonitorHeartbeat heart{monitor, clock};
    storage_shell::LittleFsVolume volume{
        {attach, library, yield, ota, heart, progress},
        storage::U3Probe::read(storage_test::kProbed)};
};

// uses-cert: stamp GOLD 602F-A152-3A4C-B3A0
TEST(MonitorHeartbeat, KeepsTheFsTaskAliveThroughAWholeSlowFormat)
{
    Rig rig;
    const core::Delay<core::ms> block{storage_shell::kBlockEraseWorstMs};
    rig.library.erases.after = [&] {
        rig.clock.at = rig.clock.at + block;
        EXPECT_FALSE(rig.monitor.anyStuck(rig.clock.at));
    };
    ASSERT_TRUE(rig.volume.format(storage::FsTarget::ExternalFlash));
    EXPECT_GT(rig.library.erases.blocks.size(), 2U);
}

// uses-cert: stamp GOLD BB98-E0DE-A7FC-DF1D
TEST(FsTaskPlan, IsTheIdlePriorityTaskNineThatTheMonitorWatches)
{
    const boot_shell::PeriodicPlan plan = storage_shell::fsTaskPlan();
    EXPECT_EQ(plan.id, boot::TaskId::Fs);
    EXPECT_STREQ(plan.name, "fs");
    EXPECT_EQ(plan.priority, 0U);
    EXPECT_EQ(plan.period, storage::kFsRoundPause);
    EXPECT_EQ(plan.stackWords, storage_test::kExpectedFsStackBytes);
}

// uses-cert: stamp GOLD CF32-1EC5-70B4-49F2
TEST(FsTaskPlan, KeepsTheWorstSilenceWithItsShortQueueWait)
{
    EXPECT_EQ(storage::kFsQueueWait, storage_test::kExpectedFsQueueWait);
    EXPECT_EQ(storage_shell::kBlockEraseWorstMs +
                  storage_shell::kFormatYieldMs +
                  storage::kFsQueueWait.value() +
                  storage::kFsRoundPause.value(),
              storage_test::kExpectedFsSilenceMs);
}

}  // namespace
