// uses-cert: stamp-file GOLD 7827-09FC-4852-B2CA
/// @file
/// Host test of the job that does nothing.

#include <gtest/gtest.h>

#include "dsp_core/task_bench.hpp"
#include "dsp_shell/idle_dsp_job.hpp"

/// A task with the idle job comes up and leaves the chip to the program.
// uses-cert: stamp GOLD 19FC-5F9C-A75F-C21A
TEST(IdleDspJob, LeavesTheDspRunning)
{
    dsp::test::TaskBench bench;
    dsp_shell::IdleDspJob job;
    dsp::DspTaskTick task{{bench.service, bench.controls, bench.mailbox,
                           bench.snapshot, bench.board.clock,
                           {bench.effects, bench.paths, bench.sound.features,
                            bench.sound.desk},
                           {bench.origin, job}},
                          bench.sweeper};
    task.tick();
    task.tick();
    EXPECT_EQ(bench.snapshot.latest().state, dsp::DspState::Running);
}
