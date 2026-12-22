// uses-cert: stamp-file GOLD 2F5C-807E-8DD4-0C94
/// @file
/// Host tests of the DSP tick behind the periodic interface.

#include <gtest/gtest.h>

#include "dsp_core/task_bench.hpp"
#include "dsp_shell/dsp_periodic.hpp"
#include "instant_at.hpp"

/// Each period is one tick: the service comes up and is published.
// uses-cert: stamp GOLD 67AA-63BD-306C-5058
TEST(DspPeriodic, RunsOneTickOfTheDspTask)
{
    dsp::test::TaskBench bench;
    dsp_shell::DspPeriodic periodic{bench.task};
    core::IPeriodic& work = periodic;
    EXPECT_EQ(bench.snapshot.latest().state, dsp::DspState::AnalogOff);
    work.tick(test_time::at(core::Delay<core::ms>{0}));
    EXPECT_EQ(bench.snapshot.latest().state, dsp::DspState::Running);
}
