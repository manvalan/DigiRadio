// uses-cert: stamp-file GOLD 50BD-D0B1-40B5-CF19
/// @file
/// Host tests of the periodic task: it starts one supervised task, and at
/// each period beats its heartbeat and ticks its work with the uptime.

#include <cstddef>
#include <cstdint>
#include <vector>

#include <gtest/gtest.h>

#include "boot/boot_constants.hpp"
#include "boot/boot_error.hpp"
#include "boot/heartbeat_monitor.hpp"
#include "boot_shell/periodic_task.hpp"
#include "fake_timing_apis.hpp"
#include "shell_test_constants.hpp"
#include "../instant_at.hpp"
#include "core/periodic.hpp"

namespace {

using test_time::at;

/// A duration of the tests.
using Delay = core::Delay<core::ms>;

/// Work that records the uptime of every tick.
// uses-cert: stamp GOLD BD47-415E-71FC-AC0F
class RecordingWork final : public core::IPeriodic {
public:
    /// Records the uptime.
    // uses-cert: stamp GOLD E51E-C47A-4BF4-4849
    void tick(core::Instant<core::ms> now) override
    {
        ticks_.push_back(now.fromOrigin());
    }

    /// Uptimes of the ticks, in order.
    // uses-cert: stamp GOLD BBBF-5C9A-4D75-4AC7
    [[nodiscard]] const std::vector<core::Delay<core::ms>>& ticks()
        const noexcept
    {
        return ticks_;
    }

private:
    std::vector<core::Delay<core::ms>> ticks_;
};

/// Identity and period of the task of the tests.
// uses-cert: stamp GOLD 54A1-9F89-2EC3-6691
boot_shell::PeriodicPlan testPlan()
{
    return boot_shell::PeriodicPlan{
        static_cast<boot::TaskId>(1), boot_shell_test::kTestTaskName,
        boot_shell_test::kTestStackWords, boot_shell_test::kTestPriority,
        boot_shell_test::kTestPeriod};
}

}  // namespace

/// Fixture: a task over fakes, with a stop condition of a few periods.
// uses-cert: stamp GOLD A88A-01F0-3278-5CFB
class PeriodicTaskFixture : public ::testing::Test {
protected:
    /// Parts of the task over the fakes, with the given stop condition.
    // uses-cert: stamp GOLD BB62-1DF1-3D62-CAB9
    boot_shell::PeriodicParts partsWith(const boot::IRunCondition& run)
    {
        return boot_shell::PeriodicParts{work_, monitor_, timeline_,
                                         timeline_, run};
    }

    /// Stop condition that ends after the test periods.
    // uses-cert: stamp GOLD 0CBE-DC93-B8A5-EEC4
    boot_shell_test::RunUntil afterTestPeriods() const
    {
        return boot_shell_test::RunUntil(
            timeline_,
            boot_shell_test::kTestPeriod *
                static_cast<std::int64_t>(boot_shell_test::kTestPeriods));
    }

    RecordingWork work_;
    boot::HeartbeatMonitor monitor_;
    boot_shell_test::FakeTimeline timeline_;
    boot_shell_test::FakeEspTaskApi tasks_;
};

/// Starting the task creates one task with the planned name, stack and
/// priority.
// uses-cert: stamp GOLD C096-C616-3C13-F43D
TEST_F(PeriodicTaskFixture, StartCreatesTheTaskOfThePlan)
{
    const auto run = afterTestPeriods();
    boot_shell::PeriodicTask task(tasks_, partsWith(run), testPlan());

    ASSERT_TRUE(task.start().has_value());

    ASSERT_TRUE(tasks_.started().has_value());
    EXPECT_STREQ(tasks_.started()->name, boot_shell_test::kTestTaskName);
    EXPECT_EQ(tasks_.started()->stackWords, boot_shell_test::kTestStackWords);
    EXPECT_EQ(tasks_.started()->priority, boot_shell_test::kTestPriority);
}

/// A task the system refuses to create is reported, not hidden.
// uses-cert: stamp GOLD D704-B27A-5A77-32BC
TEST_F(PeriodicTaskFixture, RefusedTaskCreationIsReported)
{
    tasks_.failWith(boot_shell::kEspFail);
    const auto run = afterTestPeriods();
    boot_shell::PeriodicTask task(tasks_, partsWith(run), testPlan());

    const auto started = task.start();

    ASSERT_FALSE(started.has_value());
    EXPECT_EQ(started.error(), boot::BootError::TaskStartFailed);
}

/// The heartbeat is registered at start: a task that never runs is seen as
/// stuck after the timeout.
// uses-cert: stamp GOLD D3C8-AEAA-68A1-9B2D
TEST_F(PeriodicTaskFixture, ATaskThatNeverRunsIsSeenAsStuck)
{
    const auto run = afterTestPeriods();
    boot_shell::PeriodicTask task(tasks_, partsWith(run), testPlan());
    ASSERT_TRUE(task.start().has_value());

    EXPECT_TRUE(monitor_.anyStuck(
        at(boot::kHeartbeatTimeout + Delay{1})));
}

/// Every period ticks the work with the uptime of that period.
// uses-cert: stamp GOLD 7989-7FDE-8B2C-EBD2
TEST_F(PeriodicTaskFixture, EachPeriodTicksTheWorkWithTheUptime)
{
    const auto run = afterTestPeriods();
    boot_shell::PeriodicTask task(tasks_, partsWith(run), testPlan());

    task.runPeriods();

    const std::vector<Delay> expected{
        Delay{0}, boot_shell_test::kTestPeriod,
        boot_shell_test::kTestPeriod * 2};
    EXPECT_EQ(work_.ticks(), expected);
}

/// Each period beats the heartbeat, so a task that runs past the timeout is
/// not seen as stuck.
// uses-cert: stamp GOLD 0713-8DB5-A71A-2508
TEST_F(PeriodicTaskFixture, EachPeriodBeatsTheHeartbeat)
{
    const boot_shell_test::RunUntil run(
        timeline_, boot::kHeartbeatTimeout + boot_shell_test::kTestPeriod);
    boot_shell::PeriodicTask task(tasks_, partsWith(run), testPlan());
    ASSERT_TRUE(task.start().has_value());

    task.runPeriods();

    EXPECT_FALSE(monitor_.anyStuck(timeline_.now()));
}

/// When the loop ends, the task parks itself so its stack stays alive.
// uses-cert: stamp GOLD 43AA-228C-D237-08EE
TEST_F(PeriodicTaskFixture, WhenTheLoopEndsTheTaskParksItself)
{
    const boot_shell_test::RunUntil run(timeline_, Delay{0});
    boot_shell::PeriodicTask task(tasks_, partsWith(run), testPlan());
    ASSERT_TRUE(task.start().has_value());

    const boot_shell::TaskSpec& spec = *tasks_.started();
    spec.entry(spec.context);

    EXPECT_TRUE(tasks_.suspended());
}
