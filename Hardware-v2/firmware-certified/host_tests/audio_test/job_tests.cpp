// uses-cert: stamp-file GOLD 0436-5C74-EF0F-F11E
/// @file
/// The test as a job: started, carried out on a worker, then read.

#include <gtest/gtest.h>

#include <atomic>
#include <thread>

#include "atest/job.hpp"
#include "fake_board.hpp"

namespace {

using namespace atest;
using atest::fakes::Board;

// uses-cert: stamp GOLD 0009-511C-E9B8-9677
class JobTest : public ::testing::Test {
protected:
    Board board_;
    AudioTestRunner runner_{board_.ports};
    AudioTestJob job_{runner_, board_.conditions};
};

// uses-cert: stamp GOLD E44C-14FF-A516-5938
TEST_F(JobTest, IsIdleAndDoesNothingUnstarted)
{
    job_.work();
    EXPECT_EQ(job_.status().phase, TestPhase::Idle);
    EXPECT_FALSE(job_.status().report);
    EXPECT_EQ(board_.dsp.asked.size(), 0);
}

// uses-cert: stamp GOLD 2632-D2DC-4083-D4D6
TEST_F(JobTest, StartTouchesNothingAndWorkRunsTheTest)
{
    const auto ticket = job_.start();
    ASSERT_TRUE(ticket);
    EXPECT_EQ(job_.status().phase, TestPhase::Running);
    EXPECT_EQ(job_.status().ticket, *ticket);
    EXPECT_EQ(board_.dsp.asked.size(), 0);
    job_.work();
    const AudioTestStatus done = job_.status();
    EXPECT_EQ(done.phase, TestPhase::Done);
    ASSERT_TRUE(done.report);
    EXPECT_EQ(done.report->overall, Overall::Pass);
}

// uses-cert: stamp GOLD A02E-3450-22E3-AA6F
TEST_F(JobTest, IsBusyWhileOneRuns)
{
    ASSERT_TRUE(job_.start());
    EXPECT_EQ(job_.start().error().block, StartBlock::Busy);
}

/// A second work() while the first carries the test out finds it taken.
// uses-cert: stamp GOLD 5AF1-91BE-23F7-FA5F
TEST_F(JobTest, ASecondWorkDoesNotTakeATestAlreadyTaken)
{
    ASSERT_TRUE(job_.start());
    bool asked = false;
    board_.dsp.script.onArm = [this, &asked] {
        if (!asked) {
            asked = true;
            job_.work();
        }
    };
    job_.work();
    EXPECT_EQ(board_.dsp.asked.size(), fakes::kMeasuresOfAFullRun);
}

// uses-cert: stamp GOLD 415E-2DFF-34DE-4D1E
TEST_F(JobTest, RunsOncePerPowerUp)
{
    const auto first = job_.start();
    job_.work();
    EXPECT_EQ(job_.start().error().block, StartBlock::AlreadyRun);
    board_.conditions.epoch = board_.conditions.epoch.next();
    const auto second = job_.start();
    ASSERT_TRUE(second);
    EXPECT_NE(*second, *first);
    EXPECT_FALSE(job_.status().report);
}

// uses-cert: stamp GOLD A5DC-FE4A-B8F5-3E1B
TEST_F(JobTest, SaysWhyItIsNotAdmitted)
{
    board_.conditions.updating = true;
    const StartError refused = job_.start().error();
    EXPECT_EQ(refused.block, StartBlock::NotAdmitted);
    EXPECT_EQ(refused.why, Refusal::Updating);
    EXPECT_EQ(job_.status().phase, TestPhase::Idle);
}

// uses-cert: stamp GOLD F31E-4B9D-5C32-D797
TEST_F(JobTest, ARunRefusedAtTheLastMomentDoesNotUseThePowerUp)
{
    ASSERT_TRUE(job_.start());
    board_.conditions.restarting = true;
    job_.work();
    EXPECT_EQ(
        job_.status().report->refused, Refusal::RestartScheduled);
    board_.conditions.restarting = false;
    EXPECT_TRUE(job_.start());
}

// uses-cert: stamp GOLD 2606-A01E-0C2F-03CC
TEST_F(JobTest, ACancelledStartCanBeAskedAgain)
{
    const auto ticket = job_.start();
    job_.cancel(*ticket);
    EXPECT_EQ(job_.status().phase, TestPhase::Idle);
    job_.work();
    EXPECT_EQ(board_.dsp.asked.size(), 0);
    EXPECT_TRUE(job_.start());
}

// uses-cert: stamp GOLD 6118-B3F8-286B-82E8
TEST_F(JobTest, TheStatusIsReadWhileTheWorkerRuns)
{
    ASSERT_TRUE(job_.start());
    std::atomic<bool> done{false};
    std::thread worker([this, &done] {
        job_.work();
        done = true;
    });
    while (!done) {
        EXPECT_EQ(job_.start().has_value(), false);
        static_cast<void>(job_.status());
    }
    worker.join();
    EXPECT_EQ(job_.status().phase, TestPhase::Done);
}

}  // namespace
