// uses-cert: stamp-file GOLD D6BF-921F-529C-0E4B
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
// uses-cert: stamp GOLD 265B-C060-B36F-2F74
class DspTaskTickMeter : public ::testing::Test {
protected:
    /// The first tick starts the chip; the demand is noted then.
    // uses-cert: stamp GOLD 4CAF-53B0-5EC8-0A95
    DspTaskTickMeter()
    {
        bench_.task.tick();
        bench_.demand.note(bench_.board.clock.now());
    }

    /// Lets the quiet time pass, with the demand renewed, and ticks.
    // uses-cert: stamp GOLD 34BD-2409-D4BF-14D8
    void tickAfterQuiet()
    {
        bench_.board.clock.advance(dsp::kMeterQuietAfterCommand);
        bench_.demand.note(bench_.board.clock.now());
        bench_.task.tick();
    }

    /// The sweep other tasks see.
    // uses-cert: stamp GOLD F6F6-CE7B-08EB-CA5B
    bool published() const
    {
        return bench_.snapshot.meters().has_value();
    }

    TaskBench bench_;
};

// uses-cert: stamp GOLD A6A7-497A-98F9-6D32
TEST_F(DspTaskTickMeter, NoSweepInTheTickThatStartedTheChip)
{
    EXPECT_FALSE(published());
}

// uses-cert: stamp GOLD B10B-3CAD-FC8C-7343
TEST_F(DspTaskTickMeter, PublishesASweepAndWritesNothing)
{
    const auto writes = bench_.board.bus.writes().size();
    tickAfterQuiet();
    EXPECT_TRUE(published());
    EXPECT_EQ(bench_.board.bus.writes().size(), writes);
}

// uses-cert: stamp GOLD 1A94-6523-29B6-CDE3
TEST_F(DspTaskTickMeter, WithoutDemandThereIsNoSweep)
{
    bench_.board.clock.advance(dsp::kMeterDemandWindow);
    bench_.task.tick();
    EXPECT_FALSE(published());
}

// uses-cert: stamp GOLD A64C-9DE4-30E9-8737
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

// uses-cert: stamp GOLD A4BC-F111-3485-0EAD
TEST_F(DspTaskTickMeter, LosingTheSupplyDropsTheSweep)
{
    tickAfterQuiet();
    ASSERT_TRUE(published());
    bench_.board.power.switchOff();
    tickAfterQuiet();
    EXPECT_FALSE(published());
}

// uses-cert: stamp GOLD A560-262E-9BAB-4954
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
