// uses-cert: stamp-file GOLD BAAB-5778-8B9F-1DFE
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
#include "boot/periodic.hpp"
#include "boot_shell/periodic_task.hpp"
#include "fake_timing_apis.hpp"
#include "shell_test_constants.hpp"

namespace {

/// Work that records the uptime of every tick.
// uses-cert: stamp GOLD 019A-DFEF-C238-21A0
class RecordingWork final : public boot::IPeriodic {
public:
    /// Records the uptime.
    // uses-cert: stamp GOLD 7A06-524E-8ED6-06C1
    void tick(std::uint32_t nowMs) override { ticks_.push_back(nowMs); }

    /// Uptimes of the ticks, in order.
    // uses-cert: stamp GOLD AE7A-F8C3-639A-9C83
    [[nodiscard]] const std::vector<std::uint32_t>& ticks() const noexcept
    {
        return ticks_;
    }

private:
    std::vector<std::uint32_t> ticks_;
};

/// Identity and period of the task of the tests.
// uses-cert: stamp GOLD 02A8-E57D-14AE-C363
boot_shell::PeriodicPlan testPlan()
{
    return boot_shell::PeriodicPlan{
        boot::SupervisedTask::Confirm, boot_shell_test::kTestTaskName,
        boot_shell_test::kTestStackWords, boot_shell_test::kTestPriority,
        boot_shell_test::kTestPeriodMs};
}

}  // namespace

/// Fixture: a task over fakes, with a stop condition of a few periods.
// uses-cert: stamp GOLD 50FA-A09D-FBBC-9CA4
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
    // uses-cert: stamp GOLD DE4F-9644-D3F8-B771
    boot_shell_test::RunUntil afterTestPeriods() const
    {
        return boot_shell_test::RunUntil(
            timeline_, static_cast<std::uint32_t>(
                           boot_shell_test::kTestPeriods *
                           boot_shell_test::kTestPeriodMs));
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
// uses-cert: stamp GOLD 5A17-A3F3-C0EB-E6B1
TEST_F(PeriodicTaskFixture, ATaskThatNeverRunsIsSeenAsStuck)
{
    const auto run = afterTestPeriods();
    boot_shell::PeriodicTask task(tasks_, partsWith(run), testPlan());
    ASSERT_TRUE(task.start().has_value());

    EXPECT_TRUE(monitor_.anyStuck(boot::kHeartbeatTimeoutMs + 1));
}

/// Every period ticks the work with the uptime of that period.
// uses-cert: stamp GOLD F30A-850F-6296-0FE0
TEST_F(PeriodicTaskFixture, EachPeriodTicksTheWorkWithTheUptime)
{
    const auto run = afterTestPeriods();
    boot_shell::PeriodicTask task(tasks_, partsWith(run), testPlan());

    task.runPeriods();

    const std::vector<std::uint32_t> expected{
        0, boot_shell_test::kTestPeriodMs,
        boot_shell_test::kTestPeriodMs * 2};
    EXPECT_EQ(work_.ticks(), expected);
}

/// Each period beats the heartbeat, so a task that runs past the timeout is
/// not seen as stuck.
// uses-cert: stamp GOLD A108-E139-9237-7715
TEST_F(PeriodicTaskFixture, EachPeriodBeatsTheHeartbeat)
{
    const boot_shell_test::RunUntil run(
        timeline_, boot::kHeartbeatTimeoutMs + boot_shell_test::kTestPeriodMs);
    boot_shell::PeriodicTask task(tasks_, partsWith(run), testPlan());
    ASSERT_TRUE(task.start().has_value());

    task.runPeriods();

    EXPECT_FALSE(monitor_.anyStuck(timeline_.nowMs()));
}

/// When the loop ends, the task parks itself so its stack stays alive.
// uses-cert: stamp GOLD 3D1F-EDE1-5976-0199
TEST_F(PeriodicTaskFixture, WhenTheLoopEndsTheTaskParksItself)
{
    const boot_shell_test::RunUntil run(timeline_, 0);
    boot_shell::PeriodicTask task(tasks_, partsWith(run), testPlan());
    ASSERT_TRUE(task.start().has_value());

    const boot_shell::TaskSpec& spec = *tasks_.started();
    spec.entry(spec.context);

    EXPECT_TRUE(tasks_.suspended());
}
