// uses-cert: stamp-file GOLD E0EF-EB8D-1A68-D659
/// @file
/// The output mute and test signal last asked, published with the status.

#include <gtest/gtest.h>

#include "dsp_test_constants.hpp"
#include "task_bench.hpp"

namespace {

using dsp::MuteState;
using dsp::TestSignal;
using dsp::test::TaskBench;

// uses-cert: stamp GOLD 29C5-28AD-12EA-2080
TEST(PathStateTest, ADownloadedProgramPlaysTheProgrammeUnmuted)
{
    TaskBench bench;
    bench.task.tick();
    const dsp::PathState paths = bench.snapshot.latestPaths();
    EXPECT_EQ(paths.output, MuteState::Passing);
    EXPECT_EQ(paths.signal, TestSignal::Programme);
}

// uses-cert: stamp GOLD D2F3-7FB2-4E99-B24E
TEST(PathStateTest, PublishesWhatWasAsked)
{
    TaskBench bench;
    bench.task.tick();
    ASSERT_TRUE(bench.served(dsp::SetOutputMute{MuteState::Muted}));
    ASSERT_TRUE(bench.served(dsp::SelectTestSignal{TestSignal::Tone}));
    const dsp::PathState paths = bench.snapshot.latestPaths();
    EXPECT_EQ(paths.output, MuteState::Muted);
    EXPECT_EQ(paths.signal, TestSignal::Tone);
}

// uses-cert: stamp GOLD D9D4-4814-0C16-7E3A
TEST(PathStateTest, ForgetsWhenTheChipIsNotRunning)
{
    TaskBench bench;
    bench.task.tick();
    ASSERT_TRUE(bench.served(dsp::SelectTestSignal{TestSignal::Tone}));
    bench.board.power.switchOff();
    bench.task.tick();
    EXPECT_EQ(bench.snapshot.latestPaths().signal, TestSignal::Programme);
}

}  // namespace
