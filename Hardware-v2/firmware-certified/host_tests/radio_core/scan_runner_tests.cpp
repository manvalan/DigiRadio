// uses-cert: stamp-file GOLD 8891-F4CA-137B-0DF5
/// @file
/// Host tests of the runner of the long operations.

#include <gtest/gtest.h>

#include "radio/scan_commands.hpp"
#include "radio/scan_runner.hpp"
#include "scan_fake_jobs.hpp"
#include "scan_rig.hpp"

namespace {

using radio::ScanActivity;
using radio::ScanState;
using radio::ScanStep;

/// A runner over a fake job.
// uses-cert: stamp GOLD 131E-6894-E536-2514
struct Rig {
    radio_test::ScanRig chip;
    radio_test::FakeJobs jobs;
    radio::ScanRunner runner{chip.context, jobs};
};

// uses-cert: stamp GOLD E597-A86E-64A9-8E19
TEST(ScanRunner, runsOneOperationAtATime)
{
    Rig rig;
    ASSERT_TRUE(rig.runner.start({}));

    EXPECT_EQ(rig.runner.start({}).error(), radio::RadioError::Busy);
    EXPECT_EQ(rig.runner.activity(), ScanActivity::Running);
    EXPECT_EQ(rig.chip.report().state, ScanState::Running);
}

// uses-cert: stamp GOLD 5331-6C6F-D6FB-7B3E
TEST(ScanRunner, publishesTheEndOfTheJob)
{
    Rig rig;
    ASSERT_TRUE(rig.runner.start({}));
    ASSERT_TRUE(rig.runner.advance());
    EXPECT_EQ(rig.runner.activity(), ScanActivity::Running);

    rig.jobs.job.next = ScanStep::Partial;
    ASSERT_TRUE(rig.runner.advance());

    EXPECT_EQ(rig.runner.activity(), ScanActivity::Idle);
    EXPECT_EQ(rig.chip.report().state, ScanState::Done);
    EXPECT_EQ(rig.chip.report().completeness,
              radio::ScanCompleteness::Incomplete);
}

// uses-cert: stamp GOLD 6E4D-B980-249F-83D1
TEST(ScanRunner, cancelAbortsAndFails)
{
    Rig rig;
    ASSERT_TRUE(rig.runner.start({}));

    rig.runner.cancel();

    EXPECT_EQ(rig.jobs.job.aborts, 1U);
    EXPECT_EQ(rig.chip.report().state, ScanState::Failed);
}

// uses-cert: stamp GOLD 638A-293C-5A85-DFFC
TEST(ScanRunner, dropAsksNothingOfTheJob)
{
    Rig rig;
    ASSERT_TRUE(rig.runner.start({}));

    rig.runner.drop();

    EXPECT_EQ(rig.jobs.job.aborts, 0U);
    EXPECT_EQ(rig.runner.activity(), ScanActivity::Idle);
}

// uses-cert: stamp GOLD FF1E-65DE-1454-CCDE
TEST(ScanRunner, doesNothingWhenIdle)
{
    Rig rig;

    EXPECT_TRUE(rig.runner.advance());
    rig.runner.cancel();
    rig.runner.discard();
    rig.runner.drop();

    EXPECT_EQ(rig.chip.report().state, ScanState::Idle);
}

// uses-cert: stamp GOLD 7D54-0C43-29B1-36C3
TEST(ScanCommands, drivesTheRunner)
{
    Rig rig;
    radio::ScanCommands commands{rig.runner};

    ASSERT_TRUE(commands.run(radio::command::StartScan{{}}));
    ASSERT_TRUE(commands.run(radio::command::AdvanceScan{}));
    ASSERT_TRUE(commands.run(radio::command::CancelScan{}));

    EXPECT_EQ(rig.jobs.job.turns, 1U);
    EXPECT_EQ(rig.runner.activity(), ScanActivity::Idle);
    EXPECT_FALSE(commands.run(radio::command::Refresh{}));
}

}  // namespace
