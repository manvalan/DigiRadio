// uses-cert: stamp-file GOLD 0A74-0554-E1C6-14F3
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
// uses-cert: stamp GOLD AD55-6DCF-6C24-6C7D
struct Rig {
    radio_test::ScanRig chip;
    radio_test::FakeJobs jobs;
    radio::ScanRunner runner{chip.context, jobs};
};

// uses-cert: stamp GOLD 3172-3EE6-DD41-8880
TEST(ScanRunner, runsOneOperationAtATime)
{
    Rig rig;
    ASSERT_TRUE(rig.runner.start({}));

    EXPECT_EQ(rig.runner.start({}).error(), radio::RadioError::Busy);
    EXPECT_EQ(rig.runner.activity(), ScanActivity::Running);
    EXPECT_EQ(rig.chip.report().state, ScanState::Running);
}

// uses-cert: stamp GOLD B3A8-1C5E-8E10-1D16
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

// uses-cert: stamp GOLD 61F1-648D-8C59-F245
TEST(ScanRunner, cancelAbortsAndFails)
{
    Rig rig;
    ASSERT_TRUE(rig.runner.start({}));

    rig.runner.cancel();

    EXPECT_EQ(rig.jobs.job.aborts, 1U);
    EXPECT_EQ(rig.chip.report().state, ScanState::Failed);
}

// uses-cert: stamp GOLD B205-1C5F-5AA9-3B71
TEST(ScanRunner, dropAsksNothingOfTheJob)
{
    Rig rig;
    ASSERT_TRUE(rig.runner.start({}));

    rig.runner.drop();

    EXPECT_EQ(rig.jobs.job.aborts, 0U);
    EXPECT_EQ(rig.runner.activity(), ScanActivity::Idle);
}

// uses-cert: stamp GOLD F04C-6611-55F7-5159
TEST(ScanRunner, doesNothingWhenIdle)
{
    Rig rig;

    EXPECT_TRUE(rig.runner.advance());
    rig.runner.cancel();
    rig.runner.discard();
    rig.runner.drop();

    EXPECT_EQ(rig.chip.report().state, ScanState::Idle);
}

// uses-cert: stamp GOLD F92D-0153-598C-D3C9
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
