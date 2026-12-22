// uses-cert: stamp-file GOLD 20EA-7951-8DAB-5786
/// @file
/// Host test of the job that does nothing.

#include <gtest/gtest.h>

#include "dsp_core/task_bench.hpp"
#include "dsp_shell/idle_dsp_job.hpp"

/// A task with the idle job comes up and leaves the chip to the program.
// uses-cert: stamp GOLD 60EF-E661-466D-B1E1
TEST(IdleDspJob, LeavesTheDspRunning)
{
    dsp::test::TaskBench bench;
    dsp_shell::IdleDspJob job;
    dsp::DspTaskTick task{{bench.service, bench.controls, bench.mailbox,
                           bench.snapshot, bench.board.clock,
                           {bench.effects, bench.paths, bench.sound.features},
                           {bench.origin, job}}};
    task.tick();
    task.tick();
    EXPECT_EQ(bench.snapshot.latest().state, dsp::DspState::Running);
}
