// uses-cert: stamp-file GOLD 7205-96AA-6E44-A5B2
/// @file
/// Host tests of the plan of the DSP task and of its start.

#include <gtest/gtest.h>

#include "boot_shell/fake_timing_apis.hpp"
#include "dsp_core/task_bench.hpp"
#include "dsp_shell/dsp_periodic.hpp"
#include "dsp_shell/dsp_task_constants.hpp"
#include "dsp_shell/dsp_task_plan.hpp"
#include "dsp_shell_test_constants.hpp"

namespace {

using namespace dsp_shell_test;

/// The DSP task over a fake system.
// uses-cert: stamp GOLD E43A-E474-D307-D43B
struct Rig {
    dsp::test::TaskBench bench;
    dsp_shell::DspPeriodic periodic{bench.task};
    boot::HeartbeatMonitor monitor;
    boot_shell_test::FakeTimeline time;
    boot_shell_test::RunUntil run{time, core::Delay<core::ms>{0}};
    boot_shell_test::FakeEspTaskApi tasks;
    boot_shell::PeriodicTask task{tasks,
                                  {periodic, monitor, time, time, run},
                                  dsp_shell::dspTaskPlan()};
};

}  // namespace

/// The plan carries the values of the specification.
// uses-cert: stamp GOLD F1E5-A95B-A8E8-A83B
TEST(DspTaskPlan, HoldsTheValuesOfTheTask)
{
    const auto plan = dsp_shell::dspTaskPlan();
    EXPECT_EQ(plan.name, kTaskName);
    EXPECT_EQ(plan.stackWords, kTaskStackBytes);
    EXPECT_EQ(plan.priority, kTaskPriority);
    EXPECT_EQ(plan.period.value(), kTaskPeriodMs);
    EXPECT_EQ(plan.id, boot::TaskId::Dsp);
    EXPECT_EQ(dsp_shell::kDspTaskCore.value().value(), kTaskCore);
}

/// The task is created once; a second start is refused by the monitor.
// uses-cert: stamp GOLD 36A0-6CCE-2A63-F578
TEST(DspTaskPlan, StartsOnlyOnce)
{
    Rig rig;
    ASSERT_TRUE(rig.task.start());
    ASSERT_TRUE(rig.tasks.started());
    EXPECT_EQ(rig.tasks.started()->stackWords, kTaskStackBytes);
    EXPECT_EQ(rig.task.start().error(), boot::BootError::TaskStartFailed);
}
