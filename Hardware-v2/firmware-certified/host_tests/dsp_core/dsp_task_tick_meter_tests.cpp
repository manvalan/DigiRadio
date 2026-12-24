// uses-cert: stamp-file GOLD E65E-6800-1987-7A3B
/// @file
/// When the tick of the DSP task sweeps the meters and publishes them.

#include <gtest/gtest.h>

#include <cstddef>

#include "dsp_test_constants.hpp"
#include "mailbox_test_constants.hpp"
#include "task_bench.hpp"

namespace {

using dsp::test::TaskBench;

/// A running task that someone asked for the meters.
// uses-cert: stamp GOLD 40B1-311E-3EAA-D5D3
class DspTaskTickMeter : public ::testing::Test {
protected:
    /// The first tick starts the chip; the demand is noted then.
    // uses-cert: stamp GOLD 5053-A8C5-FD77-9149
    DspTaskTickMeter()
    {
        bench_.task.tick();
        bench_.demand.note(bench_.board.clock.now());
    }

    /// Lets the quiet time pass, with the demand renewed, and ticks.
    // uses-cert: stamp GOLD F969-71A8-98E6-88C0
    void tickAfterQuiet()
    {
        bench_.board.clock.advance(dsp::kMeterQuietAfterCommand);
        bench_.demand.note(bench_.board.clock.now());
        bench_.task.tick();
    }

    /// The sweep other tasks see.
    // uses-cert: stamp GOLD 3AF4-9A64-5D6F-7343
    bool published() const
    {
        return bench_.snapshot.meters().has_value();
    }

    TaskBench bench_;
};

// uses-cert: stamp GOLD 8D6E-7F71-711B-CE6D
TEST_F(DspTaskTickMeter, NoSweepInTheTickThatStartedTheChip)
{
    EXPECT_FALSE(published());
}

// uses-cert: stamp GOLD 62A7-6FD6-67E4-ED57
TEST_F(DspTaskTickMeter, PublishesASweepAndWritesNothing)
{
    const auto writes = bench_.board.bus.writes().size();
    tickAfterQuiet();
    EXPECT_TRUE(published());
    EXPECT_EQ(bench_.board.bus.writes().size(), writes);
}

// uses-cert: stamp GOLD 1D43-853D-DE01-6511
TEST_F(DspTaskTickMeter, WithoutDemandThereIsNoSweep)
{
    bench_.board.clock.advance(dsp::kMeterDemandWindow);
    bench_.task.tick();
    EXPECT_FALSE(published());
}

// uses-cert: stamp GOLD 7A3A-91C4-80AA-B81C
TEST_F(DspTaskTickMeter, NoSweepInTheTickWithACommandNorRightAfter)
{
    bench_.board.clock.advance(dsp::kMeterQuietAfterCommand);
    bench_.demand.note(bench_.board.clock.now());
    const auto ticket = bench_.mailbox.submit(dsp::Mute{}).value();
    bench_.task.tick();
    EXPECT_TRUE(bench_.mailbox.awaitResult(ticket, dsp::test::kNoWait));
    EXPECT_FALSE(published());
    bench_.task.tick();
    EXPECT_FALSE(published());
    tickAfterQuiet();
    EXPECT_TRUE(published());
}

// uses-cert: stamp GOLD 41C9-9E7E-CFFC-0E18
TEST_F(DspTaskTickMeter, LosingTheSupplyDropsTheSweep)
{
    tickAfterQuiet();
    ASSERT_TRUE(published());
    bench_.board.power.switchOff();
    tickAfterQuiet();
    EXPECT_FALSE(published());
}

// uses-cert: stamp GOLD 9046-1CAA-A594-3340
TEST_F(DspTaskTickMeter, AForeignProgramIsNeverSwept)
{
    tickAfterQuiet();
    ASSERT_TRUE(published());
    bench_.origin.markForeign();
    const auto actions = bench_.board.log.size();
    tickAfterQuiet();
    EXPECT_FALSE(published());
    EXPECT_EQ(bench_.board.log.size(), actions + 1);
}

}  // namespace
