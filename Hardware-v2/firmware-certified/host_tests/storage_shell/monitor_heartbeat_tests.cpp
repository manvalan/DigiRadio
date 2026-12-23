// uses-cert: stamp-file GOLD 2BE0-F3FC-4345-33C0
/// @file
/// Host tests of the fs task in the heartbeat monitor, also through a whole
/// format of U3 with every block at its worst.

#include <gtest/gtest.h>

#include "boot/boot_constants.hpp"
#include "external_flash_test_constants.hpp"
#include "fake_littlefs_api.hpp"
#include "storage_core/fake_ota_state.hpp"
#include "storage_core/stepped_clock.hpp"
#include "storage/fs_task_constants.hpp"
#include "storage_shell/fs_task_plan.hpp"
#include "storage_shell/littlefs_volume.hpp"
#include "storage_shell/monitor_heartbeat.hpp"
#include "storage_shell/storage_shell_constants.hpp"

namespace {

/// Uptime the test sets.
// uses-cert: stamp GOLD 4952-64B5-206E-289F
class SetClock final : public core::IMonotonicClock {
public:
    // uses-cert: stamp GOLD 5D15-1EA6-8DA5-1EA7
    [[nodiscard]] core::Instant<core::ms> now() const override
    {
        return at;
    }

    core::Instant<core::ms> at{core::Delay<core::ms>{0}};
};

/// The fakes under the volume.
// uses-cert: stamp GOLD 55CC-821C-2C71-91E7
struct Fakes {
    storage_test::FakeAttach attach;
    storage_test::FakeLittleFs library;
    storage_test::LoggingYield yield{library.log};
    storage_test::FakeOtaState ota;
    storage_test::Timing timing;
};

/// The volume beating in a monitor where the fs task is registered.
// uses-cert: stamp GOLD E909-B80F-56A9-BA32
struct Rig : Fakes {
    // uses-cert: stamp GOLD 3CA7-0BAB-AC0D-DDF7
    Rig()
    {
        EXPECT_TRUE(
            monitor.registerTask(boot::TaskId::Fs, clock.at).has_value());
    }

    boot::HeartbeatMonitor monitor;
    SetClock clock;
    storage_shell::MonitorHeartbeat heart{monitor, clock};
    storage_shell::LittleFsVolume volume{
        {attach, library, yield, ota, heart, timing.recorder},
        storage::U3Probe::read(storage_test::kProbed)};
};

// uses-cert: stamp GOLD 5D4A-D793-AC13-532D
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

// uses-cert: stamp GOLD 2263-AF47-0045-76E1
TEST(FsTaskPlan, IsTheIdlePriorityTaskNineThatTheMonitorWatches)
{
    const boot_shell::PeriodicPlan plan = storage_shell::fsTaskPlan();
    EXPECT_EQ(plan.id, boot::TaskId::Fs);
    EXPECT_STREQ(plan.name, "fs");
    EXPECT_EQ(plan.priority, 0U);
    EXPECT_EQ(plan.period, storage::kFsRoundPause);
    EXPECT_GT(plan.stackWords, 0U);
}

// uses-cert: stamp GOLD B120-B336-20B5-E2A6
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
