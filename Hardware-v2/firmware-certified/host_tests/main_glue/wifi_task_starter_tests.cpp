// uses-cert: stamp-file GOLD 9F3A-E0D8-7F1C-421D
/// @file
/// Host tests of the starter of the Wi-Fi task: one start, and the setup
/// access point woken only when it is allowed.

#include <cstddef>

#include <gtest/gtest.h>

#include "boot/heartbeat_monitor.hpp"
#include "boot_shell/periodic_task.hpp"
#include "boot_shell/permanent_run.hpp"
#include "fake_timing_apis.hpp"
#include "../instant_at.hpp"
#include "roaming_side.hpp"
#include "shell_test_constants.hpp"

namespace {

/// Work that counts its ticks.
// uses-cert: stamp GOLD F6DC-B2F1-A21C-262A
class CountingWork final : public core::IPeriodic {
public:
    /// Counts the tick.
    // uses-cert: stamp GOLD 9A92-9105-5D00-89C8
    void tick(core::Instant<core::ms>) override { ++ticks_; }

    /// Ticks so far.
    // uses-cert: stamp GOLD 0D49-8AC3-D924-3A4F
    [[nodiscard]] std::size_t ticks() const noexcept { return ticks_; }

private:
    std::size_t ticks_ = 0;
};

/// The fakes the Wi-Fi task runs on.
// uses-cert: stamp GOLD 4A3F-37AC-6C93-DE29
struct TaskFakes {
    boot_shell_test::FakeEspTaskApi tasks;
    boot_shell_test::FakeTimeline timeline;
    boot::HeartbeatMonitor monitor;
    boot_shell::PermanentRun run;
};

/// The starter over a gate and a task on fakes.
// uses-cert: stamp GOLD 411D-7F1E-517C-21FD
class WifiTaskStarterTest : public ::testing::Test {
protected:
    /// Ticks the gate once: only a woken gate passes it on.
    // uses-cert: stamp GOLD AE6D-0A31-7D4E-80E4
    std::size_t ticksPassed()
    {
        gate_.tick(test_time::at(boot_shell_test::kTestPeriod));
        return work_.ticks();
    }

    CountingWork work_;
    setup_ap::DormantPeriodic gate_{work_};
    TaskFakes fakes_;
    boot_shell::PeriodicTask task_{
        fakes_.tasks,
        boot_shell::PeriodicParts{work_, fakes_.monitor, fakes_.timeline,
                                  fakes_.timeline, fakes_.run},
        boot_shell::PeriodicPlan{
            boot::TaskId::Wifi, boot_shell_test::kTestTaskName,
            boot_shell_test::kTestStackWords,
            boot_shell_test::kTestPriority, boot_shell_test::kTestPeriod}};
    firmware::WifiTaskStarter starter_{gate_, task_};
};

}  // namespace

/// Two calls give one start, and the later one wakes nothing more.
// uses-cert: stamp GOLD 1497-6BBF-6EBF-DE3B
TEST_F(WifiTaskStarterTest, StartsTheTaskOnce)
{
    starter_.start(boot::SetupAccess::Dormant);
    ASSERT_TRUE(fakes_.tasks.started().has_value());
    starter_.start(boot::SetupAccess::Allowed);
    EXPECT_EQ(ticksPassed(), 0U);
}

/// An allowed start wakes the access point and starts the task.
// uses-cert: stamp GOLD AF3F-989C-662F-996B
TEST_F(WifiTaskStarterTest, AllowedStartWakesTheGate)
{
    starter_.start(boot::SetupAccess::Allowed);
    EXPECT_TRUE(fakes_.tasks.started().has_value());
    EXPECT_EQ(ticksPassed(), 1U);
}

/// In minimal mode the task starts and the access point stays dormant.
// uses-cert: stamp GOLD 6EA6-985C-246A-8BAF
TEST_F(WifiTaskStarterTest, MinimalModeDoesNotWakeTheGate)
{
    starter_.start(boot::SetupAccess::Dormant);
    EXPECT_TRUE(fakes_.tasks.started().has_value());
    EXPECT_EQ(ticksPassed(), 0U);
}
