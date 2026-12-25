// uses-cert: stamp-file GOLD 49AC-91DA-1F7D-85E0
/// @file
/// Host test of the job that does nothing.

#include <gtest/gtest.h>

#include "dsp_core/task_bench.hpp"
#include "dsp_shell/idle_dsp_job.hpp"

/// A task with the idle job comes up and leaves the chip to the program.
// uses-cert: stamp GOLD 4375-7AE8-0894-8741
TEST(IdleDspJob, LeavesTheDspRunning)
{
    dsp::test::TaskBench bench;
    dsp_shell::IdleDspJob job;
    dsp::DspTaskTick task{{bench.service, bench.controls, bench.mailbox,
                           bench.snapshot, bench.board.clock,
                           {bench.effects, bench.paths, bench.sound.features},
                           {bench.origin, job, bench.hold, bench.update}},
                          bench.sweeper};
    task.tick();
    task.tick();
    EXPECT_EQ(bench.snapshot.latest().state, dsp::DspState::Running);
}
